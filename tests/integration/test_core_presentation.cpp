/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Presentation.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace presentation {
namespace test {

TEST(PresentationIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& presentation = GetPresentationHandle(client);

    ASSERT_TRUE(true);
}

TEST(PresentationIntegration, EventInjection_FocusedChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& presentation = GetPresentationHandle(client);

    // Subscribe to event
    bool event_received = false;
    bool received_payload;
    auto subscription = presentation.OnFocusedChanged([&event_received, &received_payload](const bool& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "presentation.onFocusedChanged", "params": true})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, true);
}

} // namespace test
} // namespace presentation
} // namespace core
} // namespace firebolt
