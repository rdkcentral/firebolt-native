/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/SpeechSynthesis.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace speechsynthesis {
namespace test {

TEST(SpeechSynthesisIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& speechsynthesis = GetSpeechSynthesisHandle(client);

    ASSERT_TRUE(true);
}

TEST(SpeechSynthesisIntegration, EventInjection_UtteranceEvent)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& speechsynthesis = GetSpeechSynthesisHandle(client);

    // Subscribe to event
    bool event_received = false;
    UtteranceEventPayload received_payload;
    auto subscription = speechsynthesis.OnUtteranceEvent([&event_received, &received_payload](const UtteranceEventPayload& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "speechsynthesis.onUtteranceEvent", "params": {"utteranceId": 1, "event": "playbackStarting"}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.utteranceId, 1);
    ASSERT_EQ(received_payload.event, speechsynthesis::UtteranceEvent::PlaybackStarting);
}

} // namespace test
} // namespace speechsynthesis
} // namespace core
} // namespace firebolt
