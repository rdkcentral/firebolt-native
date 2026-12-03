/*
 * Integration test for extension path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/extension/NRDP/nrdp.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace extension {
namespace nrdp {
namespace test {

TEST(NRDPIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    core::FireboltClient client(transport);

    NRDP nrdp(client);

    ASSERT_TRUE(true);
}

TEST(NRDPIntegration, EventInjection_InterfaceStatusChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    core::FireboltClient client(transport);

    NRDP nrdp(client);

    // Subscribe to event
    bool event_received = false;
    InterfaceStatusChangedPayload received_payload;
    auto subscription = nrdp.OnInterfaceStatusChanged([&event_received, &received_payload](const InterfaceStatusChangedPayload& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "nrdp.onInterfaceStatusChanged", "params": {"name": "wlan0", "enabled": true, "connected": true, "preferred": true}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.name, "wlan0");
    ASSERT_EQ(received_payload.enabled, true);
    ASSERT_EQ(received_payload.connected, true);
    ASSERT_EQ(received_payload.preferred, true);
}


TEST(NRDPIntegration, EventInjection_InterfaceConfigChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    core::FireboltClient client(transport);

    NRDP nrdp(client);

    // Subscribe to event
    bool event_received = false;
    InterfaceCfigChangedPayload received_payload;
    auto subscription = nrdp.OnInterfaceConfigChanged([&event_received, &received_payload](const InterfaceCfigChangedPayload& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "nrdp.onInterfaceConfigChanged", "params": {"interfaceName": "wlan0", "ipv4Address": "192.168.1.100", "ipv4DNSAddresses": ["8.8.8.8"], "ipv6Addresses": ["2001:db8::1"], "ipv6DNSAddresses": ["2001:4860:4860::8888"]}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.interfaceName, "wlan0");
    ASSERT_EQ(received_payload.ipv4Address, "192.168.1.100");
}


TEST(NRDPIntegration, EventInjection_InterfaceDetailsChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    core::FireboltClient client(transport);

    NRDP nrdp(client);

    // Subscribe to event
    bool event_received = false;
    InterfaceDetailsChangedPayload received_payload;
    auto subscription = nrdp.OnInterfaceDetailsChanged([&event_received, &received_payload](const InterfaceDetailsChangedPayload& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "nrdp.onInterfaceDetailsChanged", "params": {"name": "wlan0", "ssid": "MyNetwork", "bssid": "AA:BB:CC:DD:EE:FF"}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.name, "wlan0");
    ASSERT_EQ(received_payload.ssid, "MyNetwork");
    ASSERT_EQ(received_payload.bssid, "AA:BB:CC:DD:EE:FF");
}

} // namespace test
} // namespace nrdp
} // namespace core
} // namespace firebolt
