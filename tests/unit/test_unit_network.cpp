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
#include "firebolt/core/Network.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace network {
namespace test {

TEST(UnitNetwork, GetConnected_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetNetworkHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("true"));
    EXPECT_TRUE(module.GetConnected().Get(std::chrono::milliseconds(500)));
    EXPECT_NE(transport->LastSentMessage().find("network.connected"), std::string::npos);
}

TEST(UnitNetwork, GetWiFiSignalQuality_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetNetworkHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({"rssi":-55,"snr":30})"));
    auto result = module.GetWifisignalquality().Get(std::chrono::milliseconds(500));
    (void)result;
    EXPECT_NE(transport->LastSentMessage().find("network.wiFiSignalQuality"), std::string::npos);
}

TEST(UnitNetwork, OnConnectedChanged_EventDelivery) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetNetworkHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    bool value = false;
    auto sub = module.OnConnectedChanged([&](bool payload, bool cancelled) {
        received = true;
        value = payload;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("network.onConnectedChanged", "true");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));
    EXPECT_TRUE(value);
}

} // namespace test
} // namespace network
} // namespace core
} // namespace firebolt
