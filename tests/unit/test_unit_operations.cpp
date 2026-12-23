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

namespace firebolt {
namespace common {
namespace test {

TEST(UnitOperations, BoolOperation_SyncAndAsync) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("true"));
    BoolOperation op(client.Send("test.bool", "{}"));
    EXPECT_TRUE(op.Get(std::chrono::milliseconds(500)));

    bool asyncValue = false;
    BoolOperation asyncOp(client.Send("test.bool", "{}"));
    asyncOp.Then([&](bool value) { asyncValue = value; });
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return asyncValue; }));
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

TEST(UnitOperations, Operation_OnError) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysError("boom"));
    bool errorCalled = false;
    StringOperation op(client.Send("test.error", "{}"));
    op.OnError([&](const std::string&) { errorCalled = true; });
    op.Then([](const std::string&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled; }));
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

    core::device::HdrCapabilities asyncResult{};
    core::device::HdrCapabilitiesOperation asyncOp(client.Send("device.hdrCapabilities", "{}"));
    asyncOp.Then([&](const core::device::HdrCapabilities& value) { asyncResult = value; });
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return asyncResult.hdr10; }));
    EXPECT_TRUE(asyncResult.dolbyVision);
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

} // namespace test
} // namespace common
} // namespace firebolt
