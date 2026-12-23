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

TEST(Lifecycle, OnErrorOnly_ReceivesErrorCallback) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysError("boom"));

    bool errorCalled = false;
    std::string errorMessage;
    auto op = client.Send("test.fail", "{}");
    op.OnError([&](const std::string& message) {
        errorCalled = true;
        errorMessage = message;
    });

    EXPECT_TRUE(WaitFor([&] { return errorCalled; }));
    EXPECT_NE(errorMessage.find("boom"), std::string::npos);
}

TEST(Lifecycle, OperationDestroyedBeforeResponse_DoesNotCrash) {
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

TEST(Lifecycle, CancelThenLateResponse_IsDiscarded) {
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

TEST(Lifecycle, LateThenRegistration_AfterSuccess_Fires) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("5"));
    auto op = client.Send("test.lateThen", "{}");
    ASSERT_NE(op.Get(std::chrono::milliseconds(500)).find("\"result\":5"), std::string::npos);
    ASSERT_TRUE(op.IsCompleted());

    bool called = false;
    op.Then([&](const std::string&) { called = true; });
    EXPECT_TRUE(WaitFor([&] { return called; }));
}

TEST(Lifecycle, LateOnErrorRegistration_AfterSuccess_NotCalled) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("5"));
    auto op = client.Send("test.lateErr", "{}");
    ASSERT_NE(op.Get(std::chrono::milliseconds(500)).find("\"result\":5"), std::string::npos);

    bool errorCalled = false;
    op.OnError([&](const std::string&) { errorCalled = true; });
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(errorCalled);
}

TEST(Lifecycle, DisconnectFailsPendingOperations) {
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

TEST(Lifecycle, ShutdownFailsPendingAndRejectsNewSends) {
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

TEST(Lifecycle, UnsubscribeAfterShutdownSendsNothing) {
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

TEST(Lifecycle, BlockingThenCallbackDoesNotStallOtherOperations) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("1"));

    std::atomic<bool> release{false};
    auto blocking = client.Send("test.blocking", "{}");
    blocking.Then([&](const std::string&) {
        // Blocks the single dispatcher thread briefly; completion and
        // transport paths must stay responsive.
        while (!release.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    });

    auto other = client.Send("test.other", "{}");
    // Get() completes via the state CV, independent of the dispatcher.
    EXPECT_NE(other.Get(std::chrono::milliseconds(500)).find("\"result\":1"), std::string::npos);

    release = true;
}

TEST(Lifecycle, ThrowingCallbackDoesNotTerminateDispatcher) {
    auto transport = std::make_shared<MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("1"));

    auto bad = client.Send("test.bad", "{}");
    bad.Then([](const std::string&) { throw std::runtime_error("user callback bug"); });

    bool goodCalled = false;
    auto good = client.Send("test.good", "{}");
    good.Then([&](const std::string&) { goodCalled = true; });

    EXPECT_TRUE(WaitFor([&] { return goodCalled; }));
}

TEST(Lifecycle, EventDeliveryWorksWhenListenerBlocksBriefly) {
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

TEST(Lifecycle, ConcurrentSendsArriveIntact) {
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

TEST(Lifecycle, ThenCallbackCanIssueAnotherOperation) {
    auto transport = std::make_shared<MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("1"));
    FireboltClient client(transport);

    auto first = client.Send("test.first", "{}");

    std::optional<FireboltOperation> second;
    bool secondCalled = false;
    first.Then([&](const std::string&) {
        second.emplace(client.Send("test.second", "{}"));
        second->Then([&](const std::string&) { secondCalled = true; });
    });

    EXPECT_NE(first.Get(std::chrono::milliseconds(500)).find("\"result\":1"), std::string::npos);
    EXPECT_TRUE(WaitFor([&] { return transport->SentCount() >= 2u; }));
    EXPECT_TRUE(WaitFor([&] { return secondCalled; }));
}

TEST(Lifecycle, GetTimeoutLeavesOperationPending) {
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

TEST(Lifecycle, SubscriptionStateSurvivesConcurrentAccess) {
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

} // namespace test
} // namespace core
} // namespace firebolt
