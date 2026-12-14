/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/TextToSpeech.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace texttospeech {
namespace test {

TEST(TextToSpeechIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& texttospeech = GetTextToSpeechHandle(client);

    ASSERT_TRUE(true);
}

TEST(TextToSpeechIntegration, EventInjection_WillSpeak)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& texttospeech = GetTextToSpeechHandle(client);

    // Subscribe to event
    bool event_received = false;
    uint64_t received_payload;
    auto subscription = texttospeech.OnWillSpeak([&event_received, &received_payload](const uint64_t& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "texttospeech.onWillSpeak", "params": 1})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, 1);
}


TEST(TextToSpeechIntegration, EventInjection_SpeechStart)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& texttospeech = GetTextToSpeechHandle(client);

    // Subscribe to event
    bool event_received = false;
    uint64_t received_payload;
    auto subscription = texttospeech.OnSpeechStart([&event_received, &received_payload](const uint64_t& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "texttospeech.onSpeechStart", "params": 1})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, 1);
}


TEST(TextToSpeechIntegration, EventInjection_SpeechPause)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& texttospeech = GetTextToSpeechHandle(client);

    // Subscribe to event
    bool event_received = false;
    uint64_t received_payload;
    auto subscription = texttospeech.OnSpeechPause([&event_received, &received_payload](const uint64_t& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "texttospeech.onSpeechPause", "params": 1})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, 1);
}


TEST(TextToSpeechIntegration, EventInjection_SpeechResume)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& texttospeech = GetTextToSpeechHandle(client);

    // Subscribe to event
    bool event_received = false;
    uint64_t received_payload;
    auto subscription = texttospeech.OnSpeechResume([&event_received, &received_payload](const uint64_t& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "texttospeech.onSpeechResume", "params": 1})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, 1);
}


TEST(TextToSpeechIntegration, EventInjection_SpeechComplete)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& texttospeech = GetTextToSpeechHandle(client);

    // Subscribe to event
    bool event_received = false;
    uint64_t received_payload;
    auto subscription = texttospeech.OnSpeechComplete([&event_received, &received_payload](const uint64_t& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "texttospeech.onSpeechComplete", "params": 1})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, 1);
}


TEST(TextToSpeechIntegration, EventInjection_SpeechInterrupted)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& texttospeech = GetTextToSpeechHandle(client);

    // Subscribe to event
    bool event_received = false;
    uint64_t received_payload;
    auto subscription = texttospeech.OnSpeechInterrupted([&event_received, &received_payload](const uint64_t& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "texttospeech.onSpeechInterrupted", "params": 1})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, 1);
}


TEST(TextToSpeechIntegration, EventInjection_NetworkError)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& texttospeech = GetTextToSpeechHandle(client);

    // Subscribe to event
    bool event_received = false;
    uint64_t received_payload;
    auto subscription = texttospeech.OnNetworkError([&event_received, &received_payload](const uint64_t& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "texttospeech.onNetworkError", "params": 1})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, 1);
}


TEST(TextToSpeechIntegration, EventInjection_PlaybackError)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& texttospeech = GetTextToSpeechHandle(client);

    // Subscribe to event
    bool event_received = false;
    uint64_t received_payload;
    auto subscription = texttospeech.OnPlaybackError([&event_received, &received_payload](const uint64_t& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "texttospeech.onPlaybackError", "params": 1})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, 1);
}

} // namespace test
} // namespace texttospeech
} // namespace core
} // namespace firebolt
