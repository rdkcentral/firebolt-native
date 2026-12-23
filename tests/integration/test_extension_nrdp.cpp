/*
 * Integration test for extension path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/extension/nrdp/NRDP.h"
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

    auto& nrdp = GetNRDPHandle(client);

    ASSERT_TRUE(true);
}

TEST(NRDPIntegration, EventInjection_InterfaceStatusChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    core::FireboltClient client(transport);

    auto& nrdp = GetNRDPHandle(client);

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
    std::string event_json = R"({"method": "nrdp.onInterfaceStatusChanged", "params": {"name": "eth0", "enabled": true, "connected": true, "preferred": true}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.name, "eth0");
    ASSERT_EQ(received_payload.enabled, true);
    ASSERT_EQ(received_payload.connected, true);
    ASSERT_EQ(received_payload.preferred, true);
}


TEST(NRDPIntegration, EventInjection_InterfaceConfigChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    core::FireboltClient client(transport);

    auto& nrdp = GetNRDPHandle(client);

    // Subscribe to event
    bool event_received = false;
    InterfaceConfigChangedPayload received_payload;
    auto subscription = nrdp.OnInterfaceConfigChanged([&event_received, &received_payload](const InterfaceConfigChangedPayload& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "nrdp.onInterfaceConfigChanged", "params": {"interfaceName": "eth0", "ipv4Address": "192.168.1.100", "ipv4DNSAddresses": ["8.8.8.8"]}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.interfaceName, "eth0");
    ASSERT_EQ(received_payload.ipv4Address, "192.168.1.100");
    // TODO: Add assertion for ipv4DNSAddresses
}


TEST(NRDPIntegration, EventInjection_InterfaceDetailsChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    core::FireboltClient client(transport);

    auto& nrdp = GetNRDPHandle(client);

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
    std::string event_json = R"({"method": "nrdp.onInterfaceDetailsChanged", "params": {"name": "wlan0", "ssid": "MyWiFi", "bssid": "00:11:22:33:44:55"}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.name, "wlan0");
    ASSERT_TRUE(received_payload.ssid.has_value());
    ASSERT_EQ(received_payload.ssid.value(), "MyWiFi");
    ASSERT_TRUE(received_payload.bssid.has_value());
    ASSERT_EQ(received_payload.bssid.value(), "00:11:22:33:44:55");
}

} // namespace test
} // namespace nrdp
} // namespace extension
} // namespace firebolt
