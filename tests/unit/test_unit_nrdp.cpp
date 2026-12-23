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

#include "firebolt/extension/nrdp/NRDP.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace extension {
namespace nrdp {
namespace test {

TEST(UnitNRDP, Esn_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& module = GetNRDPHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"("SERIAL123")"));
    EXPECT_EQ(module.Esn().Get(std::chrono::milliseconds(500)), "SERIAL123");
    EXPECT_NE(transport->LastSentMessage().find("nrdp.esn"), std::string::npos);
}

TEST(UnitNRDP, Interfaces_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& module = GetNRDPHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"([
        {"name":"eth0","type":"ethernet","protocol":"1000base_t","enabled":true,"connected":true,"preferred":true},
        {"name":"wlan0","type":"wifi","protocol":"802_11ax","enabled":true,"connected":false,"preferred":false}
    ])"));
    auto interfaces = module.Interfaces().Get(std::chrono::milliseconds(500));
    ASSERT_EQ(interfaces.size(), 2u);
    EXPECT_EQ(interfaces[0].name, "eth0");
    EXPECT_EQ(interfaces[0].type, InterfaceType::Ethernet);
    EXPECT_EQ(interfaces[0].protocol, InterfaceProtocol::_1000base_t);
    EXPECT_TRUE(interfaces[0].enabled);
    EXPECT_TRUE(interfaces[0].connected);
    EXPECT_TRUE(interfaces[0].preferred);
    EXPECT_EQ(interfaces[1].name, "wlan0");
    EXPECT_EQ(interfaces[1].type, InterfaceType::Wifi);
    EXPECT_EQ(interfaces[1].protocol, InterfaceProtocol::_802_11ax);
    EXPECT_FALSE(interfaces[1].connected);
    EXPECT_NE(transport->LastSentMessage().find("nrdp.interfaces"), std::string::npos);
}

TEST(UnitNRDP, Interfaces_Error) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& module = GetNRDPHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("nrdp unavailable"));
    bool errorCalled = false;
    auto op = module.Interfaces();
    op.OnError([&](const std::string&) { errorCalled = true; });
    op.Then([](const std::vector<Interface>&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled; }));
}

TEST(UnitNRDP, Interfaceconfig_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& module = GetNRDPHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({
        "ipv4Address":"192.168.1.10",
        "ipv4DNSAddresses":["8.8.8.8","1.1.1.1"],
        "ipv6Addresses":["fe80::1"],
        "ipv6DNSAddresses":[]
    })"));
    auto result = module.Interfaceconfig("eth0").Get(std::chrono::milliseconds(500));
    EXPECT_EQ(result.ipv4Address, "192.168.1.10");
    ASSERT_EQ(result.ipv4DNSAddresses.size(), 2u);
    EXPECT_EQ(result.ipv4DNSAddresses[0], "8.8.8.8");
    ASSERT_EQ(result.ipv6Addresses.size(), 1u);
    EXPECT_EQ(result.ipv6Addresses[0], "fe80::1");
    EXPECT_TRUE(result.ipv6DNSAddresses.empty());
    EXPECT_NE(transport->LastSentMessage().find("nrdp.interfaceConfig"), std::string::npos);
    EXPECT_NE(transport->LastSentMessage().find("eth0"), std::string::npos);
}

TEST(UnitNRDP, Interfacestatistics_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& module = GetNRDPHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({
        "interfaceStats":{"txPackets":100,"txError":1,"txDropped":2,"txFifoErrors":0,"txCarrierErrors":0,
                          "rxPackets":200,"rxError":3,"rxDropped":4,"rxFifoErrors":0,"rxFrameErrors":0,
                          "linkTxBitRate":1000,"linkRxBitRate":1000},
        "wirelessStats":{"wirelessFrequency":5180,"wirelessQuality":70,"wirelessSignal":"-55dBm",
                         "wirelessTxBitrate":866,"wirelessRxBitrate":866,"wirelessInactiveTime":0,
                         "wirelessRxBytes":1024,"wirelessRxPackets":10,"wirelessRxDropped":0,
                         "wirelessTxBytes":2048,"wirelessTxPackets":20,"wirelessTxRetries":1,
                         "wirelessTxFailed":0,"wirelessExpectedThroughput":400}
    })"));
    auto result = module.Interfacestatistics("wlan0").Get(std::chrono::milliseconds(500));
    ASSERT_TRUE(result.interfaceStats.has_value());
    EXPECT_EQ(result.interfaceStats->txPackets, 100u);
    EXPECT_EQ(result.interfaceStats->rxPackets, 200u);
    EXPECT_EQ(result.interfaceStats->linkTxBitRate, 1000u);
    ASSERT_TRUE(result.wirelessStats.has_value());
    EXPECT_EQ(result.wirelessStats->wirelessFrequency, 5180u);
    EXPECT_EQ(result.wirelessStats->wirelessSignal, "-55dBm");
    EXPECT_EQ(result.wirelessStats->wirelessTxBitrate, 866u);
    EXPECT_NE(transport->LastSentMessage().find("nrdp.interfaceStatistics"), std::string::npos);
}

TEST(UnitNRDP, Interfacedetails_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& module = GetNRDPHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({"name":"wlan0","ssid":"MyNetwork","bssid":"aa:bb:cc:dd:ee:ff"})"));
    auto result = module.Interfacedetails("wlan0").Get(std::chrono::milliseconds(500));
    EXPECT_EQ(result.name, "wlan0");
    ASSERT_TRUE(result.ssid.has_value());
    EXPECT_EQ(result.ssid.value(), "MyNetwork");
    ASSERT_TRUE(result.bssid.has_value());
    EXPECT_EQ(result.bssid.value(), "aa:bb:cc:dd:ee:ff");
    EXPECT_NE(transport->LastSentMessage().find("nrdp.interfaceDetails"), std::string::npos);
}

TEST(UnitNRDP, OnInterfaceStatusChanged_EventAndUnsubscribe) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& module = GetNRDPHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    InterfaceStatusChangedPayload payload;
    auto sub = module.OnInterfaceStatusChanged([&](const InterfaceStatusChangedPayload& p, bool) {
        received = true;
        payload = p;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("nrdp.onInterfaceStatusChanged", R"({"name":"eth0","enabled":true,"connected":true,"preferred":false})");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));
    EXPECT_EQ(payload.name, "eth0");
    EXPECT_TRUE(payload.enabled);
    EXPECT_TRUE(payload.connected);
    EXPECT_FALSE(payload.preferred);

    size_t before = transport->SentCount();
    sub.Unsubscribe();
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > before; }));
}

TEST(UnitNRDP, OnInterfaceConfigChanged_Event) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& module = GetNRDPHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    InterfaceConfigChangedPayload payload;
    auto sub = module.OnInterfaceConfigChanged([&](const InterfaceConfigChangedPayload& p, bool) {
        received = true;
        payload = p;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("nrdp.onInterfaceConfigChanged", R"({"interfaceName":"eth0","ipv4Address":"10.0.0.5","ipv4DNSAddresses":["8.8.8.8"],"ipv6Addresses":[],"ipv6DNSAddresses":[]})");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));
    EXPECT_EQ(payload.interfaceName, "eth0");
    EXPECT_EQ(payload.ipv4Address, "10.0.0.5");
    ASSERT_EQ(payload.ipv4DNSAddresses.size(), 1u);
    EXPECT_EQ(payload.ipv4DNSAddresses[0], "8.8.8.8");

    sub.Unsubscribe();
}

TEST(UnitNRDP, OnInterfaceDetailsChanged_Event) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& module = GetNRDPHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    InterfaceDetailsChangedPayload payload;
    auto sub = module.OnInterfaceDetailsChanged([&](const InterfaceDetailsChangedPayload& p, bool) {
        received = true;
        payload = p;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("nrdp.onInterfaceDetailsChanged", R"({"name":"wlan0","ssid":"OtherNetwork"})");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));
    EXPECT_EQ(payload.name, "wlan0");
    ASSERT_TRUE(payload.ssid.has_value());
    EXPECT_EQ(payload.ssid.value(), "OtherNetwork");
    EXPECT_FALSE(payload.bssid.has_value());

    sub.Unsubscribe();
}

TEST(UnitNRDP, GetNRDPHandle_SameInstancePerClient) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& first = GetNRDPHandle(client);
    auto& second = GetNRDPHandle(client);
    EXPECT_EQ(&first, &second);
}

} // namespace test
} // namespace nrdp
} // namespace extension
} // namespace firebolt
