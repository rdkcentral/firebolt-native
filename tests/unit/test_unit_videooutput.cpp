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
#include "firebolt/core/VideoOutput.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace videooutput {
namespace test {

TEST(UnitVideoOutput, GetResolution_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetVideoOutputHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({"width":1920,"height":1080})"));
    auto result = module.GetResolution().Get(std::chrono::milliseconds(500));
    EXPECT_EQ(result.width, 1920);
    EXPECT_EQ(result.height, 1080);
    EXPECT_NE(transport->LastSentMessage().find("videooutput.resolution"), std::string::npos);
}

TEST(UnitVideoOutput, GetHdcp_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetVideoOutputHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"("hdcp2.2")"));
    EXPECT_EQ(module.GetHdcp().Get(std::chrono::milliseconds(500)), "hdcp2.2");
}

TEST(UnitVideoOutput, OnHdcpChanged_EventDelivery) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetVideoOutputHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    HdcpType value = HdcpType::None;
    auto sub = module.OnHdcpChanged([&](const HdcpType& payload, bool cancelled) {
        received = true;
        value = payload;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("videooutput.onHdcpChanged", R"("hdcp2.2")");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));
    EXPECT_EQ(value, HdcpType::Hdcp2_2);
}

TEST(UnitVideoOutput, OnResolutionChanged_EventAndUnsubscribe) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetVideoOutputHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    int width = 0;
    auto sub = module.OnResolutionChanged([&](const VideoResolution& payload, bool cancelled) {
        received = true;
        width = payload.width;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("videooutput.onResolutionChanged", R"({"width":1280,"height":720})");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));
    EXPECT_EQ(width, 1280);

    size_t before = transport->SentCount();
    sub.Unsubscribe();
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > before; }));
}

} // namespace test
} // namespace videooutput
} // namespace core
} // namespace firebolt
