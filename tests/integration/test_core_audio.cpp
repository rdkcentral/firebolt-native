/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Audio.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace audio {
namespace test {

TEST(AudioIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& audio = GetAudioHandle(client);

    ASSERT_TRUE(true);
}

TEST(AudioIntegration, EventInjection_VolumeChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& audio = GetAudioHandle(client);

    // Subscribe to event
    bool event_received = false;
    uint64_t received_payload;
    auto subscription = audio.OnVolumeChanged([&event_received, &received_payload](const uint64_t& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "audio.onVolumeChanged", "params": 50})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, 50);
}


TEST(AudioIntegration, EventInjection_MuteChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& audio = GetAudioHandle(client);

    // Subscribe to event
    bool event_received = false;
    bool received_payload;
    auto subscription = audio.OnMuteChanged([&event_received, &received_payload](const bool& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "audio.onMuteChanged", "params": true})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, true);
}

} // namespace test
} // namespace audio
} // namespace core
} // namespace firebolt
