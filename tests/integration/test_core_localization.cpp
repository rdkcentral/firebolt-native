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

    Localization localization(client);

    ASSERT_TRUE(true);
}

TEST(LocalizationIntegration, EventInjection_TimeZoneChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    Localization localization(client);

    // Subscribe to event
    bool event_received = false;
    std::string received_payload;
    auto subscription = localization.OnTimeZoneChanged([&event_received, &received_payload](const std::string& payload) {
        event_received = true;
        received_payload = payload;
    });

    // Inject event notification
    transport->InjectNotification("localization.onTimeZoneChanged", "Europe/London");

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
}

} // namespace test
} // namespace localization
} // namespace core
} // namespace firebolt
