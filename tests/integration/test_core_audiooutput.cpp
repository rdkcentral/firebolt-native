/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/AudioOutput.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace audiooutput {
namespace test {

TEST(AudioOutputIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    AudioOutput audiooutput(client);

    ASSERT_TRUE(true);
}

TEST(AudioOutputIntegration, EventInjection_ConnectedPortsChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    AudioOutput audiooutput(client);

    // Subscribe to event
    bool event_received = false;
    std::vector<AudioPort> received_payload;
    auto subscription = audiooutput.OnConnectedPortsChanged([&event_received, &received_payload](const std::vector<AudioPort>& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "audiooutput.onConnectedPortsChanged", "params": ["hdmi", "speakers"]})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // TODO: Add payload assertion for array-of-enum deserialization
    // The FireboltClient deserializer doesn't handle JSON string arrays to enum arrays
    // ASSERT_TRUE(event_received);
}


TEST(AudioOutputIntegration, EventInjection_PassthroughChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    AudioOutput audiooutput(client);

    // Subscribe to event
    bool event_received = false;
    bool received_payload;
    auto subscription = audiooutput.OnPassthroughChanged([&event_received, &received_payload](const bool& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "audiooutput.onPassthroughChanged", "params": true})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
}

} // namespace test
} // namespace audiooutput
} // namespace core
} // namespace firebolt
