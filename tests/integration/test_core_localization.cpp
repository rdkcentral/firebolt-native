/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Localization.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace localization {
namespace test {

TEST(LocalizationIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& localization = GetLocalizationHandle(client);

    ASSERT_TRUE(true);
}

TEST(LocalizationIntegration, EventInjection_CountryChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& localization = GetLocalizationHandle(client);

    // Subscribe to event
    bool event_received = false;
    std::string received_payload;
    auto subscription = localization.OnCountryChanged([&event_received, &received_payload](const std::string& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "localization.onCountryChanged", "params": "US"})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, "US");
}


TEST(LocalizationIntegration, EventInjection_PreferredAudioLanguagesChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& localization = GetLocalizationHandle(client);

    // Subscribe to event
    bool event_received = false;
    std::vector<std::string> received_payload;
    auto subscription = localization.OnPreferredAudioLanguagesChanged([&event_received, &received_payload](const std::vector<std::string>& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "localization.onPreferredAudioLanguagesChanged", "params": ["eng", "spa"]})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
}


TEST(LocalizationIntegration, EventInjection_PresentationLanguageChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& localization = GetLocalizationHandle(client);

    // Subscribe to event
    bool event_received = false;
    std::string received_payload;
    auto subscription = localization.OnPresentationLanguageChanged([&event_received, &received_payload](const std::string& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "localization.onPresentationLanguageChanged", "params": "en-US"})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, "en-US");
}


TEST(LocalizationIntegration, EventInjection_TimeZoneChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& localization = GetLocalizationHandle(client);

    // Subscribe to event
    bool event_received = false;
    std::string received_payload;
    auto subscription = localization.OnTimeZoneChanged([&event_received, &received_payload](const std::string& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "localization.onTimeZoneChanged", "params": "Europe/London"})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, "Europe/London");
}

} // namespace test
} // namespace localization
} // namespace core
} // namespace firebolt
