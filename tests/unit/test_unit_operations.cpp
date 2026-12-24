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

#include "test_helpers.h"

#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Device.h"
#include "firebolt/core/VideoOutput.h"
#include "firebolt/common/operations/BoolOperation.h"
#include "firebolt/common/operations/StringOperation.h"
#include "firebolt/common/operations/IntOperation.h"
#include "firebolt/common/operations/DoubleOperation.h"
#include "firebolt/common/operations/UInt64Operation.h"
#include "firebolt/common/operations/StringArrayOperation.h"
#include "firebolt/common/subscriptions/BoolSubscription.h"
#include "firebolt/common/subscriptions/StringSubscription.h"
#include "firebolt/common/subscriptions/UInt64Subscription.h"
#include "firebolt/common/subscriptions/StringArraySubscription.h"

#include <gtest/gtest.h>

#include <utility>

namespace firebolt {
namespace common {
namespace test {

TEST(UnitOperations, BoolOperation_SyncAndAsync) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("true"));
    BoolOperation op(client.Send("test.bool", "{}"));
    EXPECT_TRUE(op.Get(std::chrono::milliseconds(500)));

    std::atomic<bool> asyncValue{false};
    BoolOperation asyncOp(client.Send("test.bool", "{}"));
    asyncOp.Then([&](bool value) { asyncValue.store(value); });
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return asyncValue.load(); }));
}

TEST(UnitOperations, StringOperation_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"("hello")"));
    StringOperation op(client.Send("test.string", "{}"));
    EXPECT_EQ(op.Get(std::chrono::milliseconds(500)), "hello");
}

TEST(UnitOperations, IntOperation_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("42"));
    IntOperation op(client.Send("test.int", "{}"));
    EXPECT_EQ(op.Get(std::chrono::milliseconds(500)), 42);
}

TEST(UnitOperations, DoubleOperation_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("3.14"));
    DoubleOperation op(client.Send("test.double", "{}"));
    EXPECT_DOUBLE_EQ(op.Get(std::chrono::milliseconds(500)), 3.14);
}

TEST(UnitOperations, UInt64Operation_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("18446744073709551615"));
    UInt64Operation op(client.Send("test.uint64", "{}"));
    EXPECT_EQ(op.Get(std::chrono::milliseconds(500)), UINT64_MAX);
}

TEST(UnitOperations, StringArrayOperation_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"(["a","b","c"])"));
    StringArrayOperation op(client.Send("test.stringArray", "{}"));
    auto result = op.Get(std::chrono::milliseconds(500));
    ASSERT_EQ(result.size(), 3u);
    EXPECT_EQ(result[0], "a");
    EXPECT_EQ(result[2], "c");
}

TEST(UnitOperations, IntOperation_GetTimeoutThrowsOperationError) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->ClearAutoResponder();
    IntOperation op(client.Send("test.timeout", "{}"));
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() == 1u; }));

    EXPECT_THROW(op.Get(std::chrono::milliseconds(50)), OperationError);
    EXPECT_FALSE(op.HasError());
}

TEST(UnitOperations, IntOperation_GetErrorResponseThrowsOperationError) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysError("boom"));
    IntOperation op(client.Send("test.error", "{}"));

    ASSERT_TRUE(firebolt::test::WaitFor([&] { return op.HasError(); }));
    EXPECT_NE(op.GetError().find("boom"), std::string::npos);
    EXPECT_THROW(op.Get(std::chrono::milliseconds(500)), OperationError);
}

TEST(UnitOperations, IntOperation_GetMalformedPayloadThrowsOperationError) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->ClearAutoResponder();
    IntOperation op(client.Send("test.malformed", "{}"));
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() == 1u; }));
    uint64_t requestId = transport->LastRequestId();

    // A successful envelope whose payload cannot convert to int32_t must not
    // leak a nlohmann exception across the public API.
    transport->Emit(firebolt::test::MockTextTransport::ResultResponse(requestId, "{}"));
    EXPECT_THROW(op.Get(std::chrono::milliseconds(500)), OperationError);
}

TEST(UnitOperations, TypedThen_MalformedPayloadRoutesToOnError) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->ClearAutoResponder();
    IntOperation op(client.Send("test.malformedThen", "{}"));
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() == 1u; }));
    uint64_t requestId = transport->LastRequestId();

    std::atomic<bool> thenCalled{false};
    firebolt::test::PublishedValue<std::string> error;
    op.Then([&](int32_t) { thenCalled.store(true); });
    op.OnError([&](const std::string& message) { error.Publish(message); });

    // "{}" cannot deserialize to int32_t: Then must not fire and the failure
    // must surface through OnError instead of throwing on the dispatcher.
    transport->Emit(firebolt::test::MockTextTransport::ResultResponse(requestId, "{}"));

    ASSERT_TRUE(error.Wait());
    EXPECT_FALSE(thenCalled.load());
    EXPECT_NE(error.value.find("Malformed operation response"), std::string::npos);

    // The local error must also be visible through the synchronous queries:
    // the stored response is still the original success envelope.
    EXPECT_TRUE(op.HasError());
    EXPECT_NE(op.GetError().find("Malformed operation response"), std::string::npos);
}

TEST(UnitOperations, Operation_OnError) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysError("boom"));
    std::atomic<bool> errorCalled{false};
    StringOperation op(client.Send("test.error", "{}"));
    op.OnError([&](const std::string&) { errorCalled.store(true); });
    op.Then([](const std::string&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled.load(); }));
}

TEST(UnitOperations, ThenCallbackCycleBrokenAfterCompletion) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->ClearAutoResponder();
    std::weak_ptr<int> weak;
    {
        IntOperation op(client.Send("test.cycle", "{}"));
        ASSERT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() == 1u; }));
        uint64_t requestId = transport->LastRequestId();

        auto detector = std::make_shared<int>(0);
        weak = detector;
        std::atomic<bool> fired{false};
        op.Then([detector, &fired](int32_t value) { fired.store(value == 42); });

        transport->Emit(firebolt::test::MockTextTransport::ResultResponse(requestId, "42"));
        EXPECT_TRUE(firebolt::test::WaitFor([&] { return fired.load(); }));
        EXPECT_EQ(op.Get(std::chrono::milliseconds(100)), 42);
    }

    // The stored Then() lambda captures the operation's Impl; once the
    // operation is destroyed the captured detector must be releasable.
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return weak.expired(); }));
}

TEST(UnitOperations, ThenCallbackCycleBrokenAfterError) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysError("boom"));
    std::weak_ptr<int> weak;
    {
        IntOperation op(client.Send("test.cycleErr", "{}"));
        auto detector = std::make_shared<int>(0);
        weak = detector;

        std::atomic<bool> errorFired{false};
        op.OnError([&](const std::string&) { errorFired.store(true); });
        op.Then([detector](int32_t) {});

        EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorFired.load(); }));
    }

    EXPECT_TRUE(firebolt::test::WaitFor([&] { return weak.expired(); }));
}

TEST(UnitOperations, CallbackCycleBrokenAfterCancel) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->ClearAutoResponder();
    std::weak_ptr<FireboltOperation> weak;
    {
        auto op = std::make_shared<FireboltOperation>(client.Send("test.cancel", "{}"));
        weak = op;
        ASSERT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() == 1u; }));

        // The callback captures the operation itself, forming a cycle through
        // the stored callback box.
        op->Then([op](const std::string&) {});
        EXPECT_TRUE(op->Cancel());

        // Late registration on a cancelled operation must not retain the cycle.
        op->Then([op](const std::string&) {});
    }

    EXPECT_TRUE(firebolt::test::WaitFor([&] { return weak.expired(); }));
}

TEST(UnitSubscriptions, BoolSubscription_Lifecycle) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    BoolSubscription sub(client.Subscribe("test.boolEvent", [](const std::string&) {}));
    ASSERT_TRUE(sub.IsValid());
    ASSERT_TRUE(sub.IsActive());

    size_t before = transport->SentCount();
    sub.Unsubscribe();
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > before; }));
}

TEST(UnitSubscriptions, StringSubscription_Lifecycle) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    StringSubscription sub(client.Subscribe("test.stringEvent", [](const std::string&) {}));
    ASSERT_TRUE(sub.IsValid());
    ASSERT_TRUE(sub.IsActive());
    sub.Unsubscribe();
}

TEST(UnitSubscriptions, UInt64Subscription_Lifecycle) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    UInt64Subscription sub(client.Subscribe("test.uint64Event", [](const std::string&) {}));
    ASSERT_TRUE(sub.IsValid());
    ASSERT_TRUE(sub.IsActive());
    sub.Unsubscribe();
}

TEST(UnitOperations, HdrCapabilitiesOperation_SyncAndAsync) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(
        R"({"hdr10":true,"hdr10Plus":false,"dolbyVision":true,"hlg":false})"));
    core::device::HdrCapabilitiesOperation op(client.Send("device.hdrCapabilities", "{}"));
    auto result = op.Get(std::chrono::milliseconds(500));
    EXPECT_TRUE(result.hdr10);
    EXPECT_FALSE(result.hdr10Plus);
    EXPECT_TRUE(result.dolbyVision);
    EXPECT_FALSE(result.hlg);

    firebolt::test::PublishedValue<core::device::HdrCapabilities> asyncResult;
    core::device::HdrCapabilitiesOperation asyncOp(client.Send("device.hdrCapabilities", "{}"));
    asyncOp.Then([&](const core::device::HdrCapabilities& value) { asyncResult.Publish(value); });
    ASSERT_TRUE(asyncResult.Wait());
    EXPECT_TRUE(asyncResult.value.hdr10);
    EXPECT_TRUE(asyncResult.value.dolbyVision);
}

TEST(UnitOperations, VideoResolutionOperation_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({"width":1920,"height":1080})"));
    core::videooutput::VideoResolutionOperation op(client.Send("videoOutput.resolution", "{}"));
    auto result = op.Get(std::chrono::milliseconds(500));
    EXPECT_EQ(result.width, 1920u);
    EXPECT_EQ(result.height, 1080u);
}

TEST(UnitSubscriptions, HdrCapabilitiesSubscription_Lifecycle) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    core::device::HdrCapabilitiesSubscription sub(
        client.Subscribe("device.onHdrCapabilitiesChanged", [](const std::string&) {}));
    ASSERT_TRUE(sub.IsValid());
    ASSERT_TRUE(sub.IsActive());
    sub.Unsubscribe();
}

TEST(UnitSubscriptions, VideoResolutionSubscription_Lifecycle) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    core::videooutput::VideoResolutionSubscription sub(
        client.Subscribe("videoOutput.onResolutionChanged", [](const std::string&) {}));
    ASSERT_TRUE(sub.IsValid());
    ASSERT_TRUE(sub.IsActive());
    sub.Unsubscribe();
}

TEST(UnitSubscriptions, HdcpTypeSubscription_Lifecycle) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    core::videooutput::HdcpTypeSubscription sub(
        client.Subscribe("videoOutput.onHdcpTypeChanged", [](const std::string&) {}));
    ASSERT_TRUE(sub.IsValid());
    ASSERT_TRUE(sub.IsActive());
    sub.Unsubscribe();
}

TEST(UnitSubscriptions, StringArraySubscription_Lifecycle) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    StringArraySubscription sub(client.Subscribe("test.arrayEvent", [](const std::string&) {}));
    ASSERT_TRUE(sub.IsValid());
    ASSERT_TRUE(sub.IsActive());
    sub.Unsubscribe();
}

TEST(UnitSubscriptions, MoveAssignmentUnsubscribesReplacedState) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));

    std::atomic<bool> firstFired{false};
    std::atomic<bool> secondFired{false};
    FireboltSubscription first(client.Subscribe("test.first", [&](const std::string&) { firstFired.store(true); }));
    FireboltSubscription second(client.Subscribe("test.second", [&](const std::string&) { secondFired.store(true); }));
    ASSERT_TRUE(first.IsActive());
    ASSERT_TRUE(second.IsActive());

    // Move-assigning replaces first's shared state; the replaced listener must
    // be removed from the registry even though no wrapper destructor runs.
    first = std::move(second);

    transport->EmitEvent("test.first", "{}");
    transport->EmitEvent("test.second", "{}");

    EXPECT_TRUE(firebolt::test::WaitFor([&] { return secondFired.load(); }));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(firstFired.load());
    EXPECT_TRUE(first.IsActive());
}

template <typename Subscription>
void ExpectMoveAssignment(core::FireboltClient& client, const std::string& event) {
    Subscription source(client.Subscribe(event + ".source", [](const std::string&) {}));
    Subscription target(client.Subscribe(event + ".target", [](const std::string&) {}));

    target = std::move(source);

    EXPECT_TRUE(target.IsValid());
    EXPECT_TRUE(target.IsActive());
}

TEST(UnitSubscriptions, BoolSubscription_MoveAssignment) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    ExpectMoveAssignment<BoolSubscription>(client, "test.boolMove");
}

TEST(UnitSubscriptions, StringSubscription_MoveAssignment) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    ExpectMoveAssignment<StringSubscription>(client, "test.stringMove");
}

TEST(UnitSubscriptions, UInt64Subscription_MoveAssignment) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    ExpectMoveAssignment<UInt64Subscription>(client, "test.uint64Move");
}

TEST(UnitSubscriptions, StringArraySubscription_MoveAssignment) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    ExpectMoveAssignment<StringArraySubscription>(client, "test.arrayMove");
}

template <typename Subscription>
void ExpectMoveConstruction(core::FireboltClient& client, const std::string& event) {
    Subscription source(client.Subscribe(event + ".source", [](const std::string&) {}));
    Subscription target(std::move(source));

    EXPECT_TRUE(target.IsValid());
    EXPECT_TRUE(target.IsActive());
}

TEST(UnitSubscriptions, BoolSubscription_MoveConstruction) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    ExpectMoveConstruction<BoolSubscription>(client, "test.boolMoveCtor");
}

TEST(UnitSubscriptions, StringSubscription_MoveConstruction) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    ExpectMoveConstruction<StringSubscription>(client, "test.stringMoveCtor");
}

TEST(UnitSubscriptions, UInt64Subscription_MoveConstruction) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    ExpectMoveConstruction<UInt64Subscription>(client, "test.uint64MoveCtor");
}

TEST(UnitSubscriptions, StringArraySubscription_MoveConstruction) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    ExpectMoveConstruction<StringArraySubscription>(client, "test.arrayMoveCtor");
}

} // namespace test
} // namespace common
} // namespace firebolt
