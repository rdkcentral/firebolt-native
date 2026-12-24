/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Accessibility.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace accessibility {
namespace test {

TEST(AccessibilityIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& accessibility = GetAccessibilityHandle(client);

    ASSERT_TRUE(true);
}

TEST(AccessibilityIntegration, EventInjection_AudioDescriptionChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& accessibility = GetAccessibilityHandle(client);

    // Subscribe to event
    bool event_received = false;
    bool received_payload;
    auto subscription = accessibility.OnAudioDescriptionChanged([&event_received, &received_payload](const bool& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "accessibility.onAudioDescriptionChanged", "params": true})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, true);
}


TEST(AccessibilityIntegration, EventInjection_ClosedCaptionsSettingsChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& accessibility = GetAccessibilityHandle(client);

    // Subscribe to event
    bool event_received = false;
    ClosedCaptionsSettings received_payload;
    auto subscription = accessibility.OnClosedCaptionsSettingsChanged([&event_received, &received_payload](const ClosedCaptionsSettings& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "accessibility.onClosedCaptionsSettingsChanged", "params": {"enabled": true, "preferredLanguages": ["eng", "spa"]}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.enabled, true);
    // TODO: Add assertion for preferredLanguages
}


TEST(AccessibilityIntegration, EventInjection_HighContrastUIChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& accessibility = GetAccessibilityHandle(client);

    // Subscribe to event
    bool event_received = false;
    bool received_payload;
    auto subscription = accessibility.OnHighContrastUIChanged([&event_received, &received_payload](const bool& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "accessibility.onHighContrastUIChanged", "params": true})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, true);
}


TEST(AccessibilityIntegration, EventInjection_VoiceGuidanceSettingsChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& accessibility = GetAccessibilityHandle(client);

    // Subscribe to event
    bool event_received = false;
    VoiceGuidanceSettings received_payload;
    auto subscription = accessibility.OnVoiceGuidanceSettingsChanged([&event_received, &received_payload](const VoiceGuidanceSettings& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "accessibility.onVoiceGuidanceSettingsChanged", "params": {"enabled": true, "rate": 1.0, "navigationHints": true}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.enabled, true);
    ASSERT_EQ(received_payload.rate, 1.0);
    ASSERT_EQ(received_payload.navigationHints, true);
}

} // namespace test
} // namespace accessibility
} // namespace core
} // namespace firebolt
