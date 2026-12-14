/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Device.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace device {
namespace test {

TEST(DeviceIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& device = GetDeviceHandle(client);

    ASSERT_TRUE(true);
}

TEST(DeviceIntegration, EventInjection_NameChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& device = GetDeviceHandle(client);

    // Subscribe to event
    bool event_received = false;
    std::string received_payload;
    auto subscription = device.OnNameChanged([&event_received, &received_payload](const std::string& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "device.onNameChanged", "params": "Bedroom TV"})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, "Bedroom TV");
}


TEST(DeviceIntegration, EventInjection_HdrChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& device = GetDeviceHandle(client);

    // Subscribe to event
    bool event_received = false;
    HdrCapabilities received_payload;
    auto subscription = device.OnHdrChanged([&event_received, &received_payload](const HdrCapabilities& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "device.onHdrChanged", "params": {"hdr10": true, "hdr10Plus": false, "dolbyVision": true, "hlg": false}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.hdr10, true);
    ASSERT_EQ(received_payload.hdr10Plus, false);
    ASSERT_EQ(received_payload.dolbyVision, true);
    ASSERT_EQ(received_payload.hlg, false);
}


TEST(DeviceIntegration, EventInjection_DolbyAtmosExperienceAvailableChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& device = GetDeviceHandle(client);

    // Subscribe to event
    bool event_received = false;
    bool received_payload;
    auto subscription = device.OnDolbyAtmosExperienceAvailableChanged([&event_received, &received_payload](const bool& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "device.onDolbyAtmosExperienceAvailableChanged", "params": true})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, true);
}

} // namespace test
} // namespace device
} // namespace core
} // namespace firebolt
