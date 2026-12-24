/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2026 RDK Management.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// Lifecycle hardening tests for FireboltClient / FireboltOperation /
// FireboltSubscription (openspec change harden-core-client-lifecycle).

#include "test_helpers.h"

#include "firebolt/core/FireboltClient.h"
#include "firebolt/common/FireboltOperation.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace firebolt {
namespace core {
namespace test {

using firebolt::test::MockTextTransport;
using firebolt::test::WaitFor;
using firebolt::common::FireboltOperation;
using firebolt::common::FireboltSubscription;

TEST(ClientLifecycle, OnErrorOnly_ReceivesErrorCallback) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysError("boom"));

    firebolt::test::PublishedValue<std::string> error;
    auto op = client.Send("test.fail", "{}");
    op.OnError([&](const std::string& message) {
        error.Publish(message);
    });

    ASSERT_TRUE(error.Wait());
    EXPECT_NE(error.value.find("boom"), std::string::npos);
}

TEST(ClientLifecycle, OperationDestroyedBeforeResponse_DoesNotCrash) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->ClearAutoResponder();

    uint64_t requestId = 0;
    {
        auto op = client.Send("test.late", "{}");
        ASSERT_TRUE(WaitFor([&] { return transport->SentCount() == 1u; }));
        requestId = transport->LastRequestId();
    } // FireboltOperation destroyed while the request is still pending

    // The late response must complete the orphaned state without touching
    // the destroyed wrapper.
    transport->Emit(MockTextTransport::ResultResponse(requestId, "42"));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    SUCCEED();
}

TEST(ClientLifecycle, CancelThenLateResponse_IsDiscarded) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->ClearAutoResponder();

    auto op = client.Send("test.cancel", "{}");
    ASSERT_TRUE(WaitFor([&] { return transport->SentCount() == 1u; }));
    uint64_t requestId = transport->LastRequestId();

    ASSERT_TRUE(op.Cancel());
    EXPECT_TRUE(op.IsCompleted());

    // A second pending op must be unaffected by the discarded response.
    transport->SetAutoResponder(firebolt::test::AlwaysResult("7"));
    auto other = client.Send("test.other", "{}");
    EXPECT_NE(other.Get(std::chrono::milliseconds(500)).find("\"result\":7"), std::string::npos);

    transport->Emit(MockTextTransport::ResultResponse(requestId, "99"));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_TRUE(op.IsCompleted());
}

TEST(ClientLifecycle, LateThenRegistration_AfterSuccess_Fires) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("5"));
    auto op = client.Send("test.lateThen", "{}");
    ASSERT_NE(op.Get(std::chrono::milliseconds(500)).find("\"result\":5"), std::string::npos);
    ASSERT_TRUE(op.IsCompleted());

    std::atomic<bool> called{false};
    op.Then([&](const std::string&) { called.store(true); });
    EXPECT_TRUE(WaitFor([&] { return called.load(); }));
}

TEST(ClientLifecycle, LateOnErrorRegistration_AfterSuccess_NotCalled) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("5"));
    auto op = client.Send("test.lateErr", "{}");
    ASSERT_NE(op.Get(std::chrono::milliseconds(500)).find("\"result\":5"), std::string::npos);

    std::atomic<bool> errorCalled{false};
    op.OnError([&](const std::string&) { errorCalled.store(true); });
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(errorCalled.load());
}

TEST(ClientLifecycle, ResultStringContainingError_FiresSuccessCallback) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->ClearAutoResponder();
    auto op = client.Send("test.resultError", "{}");
    ASSERT_TRUE(WaitFor([&] { return transport->SentCount() == 1u; }));
    uint64_t requestId = transport->LastRequestId();

    std::atomic<bool> successCalled{false};
    std::atomic<bool> errorCalled{false};
    op.Then([&](const std::string&) { successCalled.store(true); });
    op.OnError([&](const std::string&) { errorCalled.store(true); });

    // {"result":"error"} contains the substring "error" but has no top-level
    // JSON-RPC error member; it must be delivered as a success.
    transport->Emit(MockTextTransport::ResultResponse(requestId, "\"error\""));

    EXPECT_TRUE(WaitFor([&] { return successCalled.load(); }));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(errorCalled.load());
}

TEST(ClientLifecycle, ResultWithNestedErrorMember_IsNotTreatedAsError) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({"nested":{"error":"x"}})"));
    auto op = client.Send("test.nestedError", "{}");

    ASSERT_NE(op.Get(std::chrono::milliseconds(500)).find("\"result\""), std::string::npos);
    EXPECT_FALSE(op.HasError());
    EXPECT_TRUE(op.GetError().empty());
}

TEST(ClientLifecycle, DisconnectFailsPendingOperations) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->ClearAutoResponder();
    auto op = client.Send("test.pending", "{}");
    ASSERT_TRUE(WaitFor([&] { return transport->SentCount() == 1u; }));
    ASSERT_FALSE(op.IsCompleted());

    transport->setConnected(false);

    auto response = op.Get(std::chrono::milliseconds(500));
    EXPECT_TRUE(op.IsCompleted());
    EXPECT_NE(response.find("\"error\""), std::string::npos);
}

TEST(ClientLifecycle, ShutdownFailsPendingAndRejectsNewSends) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->ClearAutoResponder();
    auto pending = client.Send("test.pending", "{}");
    ASSERT_TRUE(WaitFor([&] { return transport->SentCount() == 1u; }));

    client.shutdown();

    auto response = pending.Get(std::chrono::milliseconds(500));
    EXPECT_NE(response.find("\"error\""), std::string::npos);

    size_t sentBefore = transport->SentCount();
    auto late = client.Send("test.late", "{}");
    EXPECT_TRUE(late.IsCompleted());
    EXPECT_NE(late.Get(std::chrono::milliseconds(100)).find("\"error\""), std::string::npos);
    EXPECT_EQ(transport->SentCount(), sentBefore);
}

TEST(ClientLifecycle, UnsubscribeAfterShutdownSendsNothing) {
    auto transport = std::make_shared<MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    FireboltClient client(transport);

    auto sub = client.Subscribe("test.event", [](const std::string&) {});
    ASSERT_TRUE(sub.IsValid());
    ASSERT_TRUE(WaitFor([&] { return transport->SentCount() > 0u; }));

    client.shutdown();
    size_t sentAtShutdown = transport->SentCount();

    sub.Unsubscribe();
    sub = FireboltSubscription(nullptr);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(transport->SentCount(), sentAtShutdown);
}

TEST(ClientLifecycle, BlockingThenCallbackDoesNotStallOtherOperations) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("1"));

    // Shared ownership: the dispatcher may run this callback after the test
    // body returns, so the flag must outlive the stack frame.
    auto release = std::make_shared<std::atomic<bool>>(false);
    auto done = std::make_shared<std::atomic<bool>>(false);
    auto blocking = client.Send("test.blocking", "{}");
    blocking.Then([release, done](const std::string&) {
        // Blocks the single dispatcher thread briefly; completion and
        // transport paths must stay responsive.
        while (!release->load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        done->store(true);
    });

    auto other = client.Send("test.other", "{}");
    // Get() completes via the state CV, independent of the dispatcher.
    EXPECT_NE(other.Get(std::chrono::milliseconds(500)).find("\"result\":1"), std::string::npos);

    release->store(true);
    EXPECT_TRUE(WaitFor([&] { return done->load(); }));
}

TEST(ClientLifecycle, ThrowingCallbackDoesNotTerminateDispatcher) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("1"));

    auto bad = client.Send("test.bad", "{}");
    bad.Then([](const std::string&) { throw std::runtime_error("user callback bug"); });

    std::atomic<bool> goodCalled{false};
    auto good = client.Send("test.good", "{}");
    good.Then([&](const std::string&) { goodCalled.store(true); });

    EXPECT_TRUE(WaitFor([&] { return goodCalled.load(); }));
}

TEST(ClientLifecycle, EventDeliveryWorksWhenListenerBlocksBriefly) {
    auto transport = std::make_shared<MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    FireboltClient client(transport);

    std::atomic<int> delivered{0};
    auto sub = client.Subscribe("test.event", [&](const std::string&) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        delivered++;
    });
    ASSERT_TRUE(sub.IsActive());
    ASSERT_TRUE(WaitFor([&] { return transport->SentCount() > 0u; }));

    transport->EmitEvent("test.event", "{}");
    transport->EmitEvent("test.event", "{}");

    EXPECT_TRUE(WaitFor([&] { return delivered.load() == 2; }, std::chrono::milliseconds(2000)));
}

TEST(ClientLifecycle, ConcurrentSendsArriveIntact) {
    auto transport = std::make_shared<MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("1"));
    FireboltClient client(transport);

    constexpr int kCount = 16;
    std::vector<std::thread> threads;
    std::vector<FireboltOperation> ops;
    ops.reserve(kCount);
    std::mutex opsMutex;

    for (int i = 0; i < kCount; ++i) {
        threads.emplace_back([&] {
            auto op = client.Send("test.concurrent", "{}");
            std::lock_guard<std::mutex> lock(opsMutex);
            ops.push_back(std::move(op));
        });
    }
    for (auto& t : threads) {
        t.join();
    }

    EXPECT_TRUE(WaitFor([&] { return transport->SentCount() == static_cast<size_t>(kCount); }));

    // Every request must be a well-formed JSON-RPC call with a unique id.
    std::vector<uint64_t> ids;
    for (const auto& sent : transport->SentMessages()) {
        auto node = nlohmann::json::parse(sent, nullptr, false);
        ASSERT_FALSE(node.is_discarded());
        ASSERT_TRUE(node.contains("id"));
        ASSERT_TRUE(node.contains("method"));
        ids.push_back(node["id"].get<uint64_t>());
    }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    EXPECT_EQ(ids.size(), static_cast<size_t>(kCount));

    for (auto& op : ops) {
        EXPECT_NE(op.Get(std::chrono::milliseconds(500)).find("\"result\":1"), std::string::npos);
    }
}

TEST(ClientLifecycle, ThenCallbackCanIssueAnotherOperation) {
    auto transport = std::make_shared<MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("1"));
    FireboltClient client(transport);

    auto first = client.Send("test.first", "{}");

    std::optional<FireboltOperation> second;
    std::atomic<bool> secondCalled{false};
    first.Then([&](const std::string&) {
        second.emplace(client.Send("test.second", "{}"));
        second->Then([&](const std::string&) { secondCalled.store(true); });
    });

    EXPECT_NE(first.Get(std::chrono::milliseconds(500)).find("\"result\":1"), std::string::npos);
    EXPECT_TRUE(WaitFor([&] { return transport->SentCount() >= 2u; }));
    EXPECT_TRUE(WaitFor([&] { return secondCalled.load(); }));
}

TEST(ClientLifecycle, GetTimeoutLeavesOperationPending) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->ClearAutoResponder();
    auto op = client.Send("test.timeout", "{}");
    ASSERT_TRUE(WaitFor([&] { return transport->SentCount() == 1u; }));
    uint64_t requestId = transport->LastRequestId();

    EXPECT_TRUE(op.Get(std::chrono::milliseconds(50)).empty());
    EXPECT_FALSE(op.IsCompleted());
    EXPECT_FALSE(op.HasError());

    // The operation remains completable after the timed-out wait.
    transport->Emit(MockTextTransport::ResultResponse(requestId, "9"));
    EXPECT_TRUE(WaitFor([&] { return op.IsCompleted(); }));
    EXPECT_NE(op.Get(std::chrono::milliseconds(100)).find("\"result\":9"), std::string::npos);
}

TEST(ClientLifecycle, SubscriptionStateSurvivesConcurrentAccess) {
    auto transport = std::make_shared<MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    FireboltClient client(transport);

    auto sub = client.Subscribe("test.event", [](const std::string&) {});
    ASSERT_TRUE(sub.IsValid());
    ASSERT_TRUE(WaitFor([&] { return transport->SentCount() > 0u; }));

    std::atomic<bool> stop{false};
    std::vector<std::thread> threads;
    for (int i = 0; i < 4; ++i) {
        threads.emplace_back([&] {
            while (!stop.load()) {
                sub.IsActive();
                sub.IsValid();
            }
        });
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    stop = true;
    for (auto& t : threads) {
        t.join();
    }

    // Unsubscribe must be idempotent-safe even if raced with handle teardown.
    EXPECT_TRUE(sub.Unsubscribe() || !sub.IsActive());
    sub.Unsubscribe();
}

TEST(ClientLifecycle, DisconnectCancellationListenerCallingShutdownDoesNotDeadlock) {
    auto transport = std::make_shared<MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    FireboltClient client(transport);

    std::atomic<bool> listenerDone{false};
    auto sub = client.Subscribe("test.cancelShutdown", [&](const std::string& message) {
        if (message.empty()) {
            // Runs on the dispatcher thread inside CancelAll's delivery. With
            // a blocking CancelAll this deadlocks: shutdown() waits for the
            // in-flight transport callback that is itself waiting here.
            client.shutdown();
            listenerDone.store(true);
        }
    });
    ASSERT_TRUE(sub.IsValid());
    ASSERT_TRUE(WaitFor([&] { return transport->SentCount() > 0u; }));

    transport->setConnected(false);

    EXPECT_TRUE(WaitFor([&] { return listenerDone.load(); }, std::chrono::seconds(2)));
}

TEST(ClientLifecycle, SendFailureDeliversOnErrorForFireAndForget) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);
    transport->SetSendOk(false);

    // Fire-and-forget: the temporary FireboltOperation is destroyed after
    // OnError(), leaving the pending map as the operation state's last
    // owner. The sender must retain the state before erasing that entry or
    // the error handler is never invoked.
    firebolt::test::PublishedValue<std::string> error;
    client.Send("test.sendFail", "{}").OnError(
        [&](const std::string& message) { error.Publish(message); });

    ASSERT_TRUE(error.Wait());
    EXPECT_NE(error.value.find("Failed to send request"), std::string::npos);
}

TEST(ClientLifecycle, RejectedAckCancellationListenerCallingShutdownDoesNotDeadlock) {
    auto transport = std::make_shared<MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    FireboltClient client(transport);

    std::atomic<bool> listenerDone{false};
    auto sub = client.Subscribe("test.ackCancelShutdown", [&](const std::string& message) {
        if (message.empty()) {
            client.shutdown();
            listenerDone.store(true);
        }
    });
    ASSERT_TRUE(sub.IsValid());
    ASSERT_TRUE(WaitFor([&] { return transport->SentCount() > 0u; }));
    uint64_t requestId = transport->LastRequestId();

    // A rejected subscription ACK routes through CancelSubscription on the
    // transport-callback path; the listener's shutdown() must not deadlock.
    transport->Emit(MockTextTransport::ErrorResponse(requestId, "denied"));

    EXPECT_TRUE(WaitFor([&] { return listenerDone.load(); }, std::chrono::seconds(2)));
}

} // namespace test
} // namespace core
} // namespace firebolt
