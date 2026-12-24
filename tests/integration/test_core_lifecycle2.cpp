/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Lifecycle2.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace lifecycle2 {
namespace test {

TEST(Lifecycle2Integration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& lifecycle2 = GetLifecycle2Handle(client);

    ASSERT_TRUE(true);
}

TEST(Lifecycle2Integration, EventInjection_StateChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& lifecycle2 = GetLifecycle2Handle(client);

    // Subscribe to event
    bool event_received = false;
    StateChangedEvent received_payload;
    auto subscription = lifecycle2.OnStateChanged([&event_received, &received_payload](const StateChangedEvent& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "lifecycle2.onStateChanged", "params": {"oldState": "paused", "newState": "active"}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.oldState, lifecycle2::LifecycleState::Paused);
    ASSERT_EQ(received_payload.newState, lifecycle2::LifecycleState::Active);
}

} // namespace test
} // namespace lifecycle2
} // namespace core
} // namespace firebolt
