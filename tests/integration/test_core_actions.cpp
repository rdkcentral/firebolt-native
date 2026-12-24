/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Actions.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace actions {
namespace test {

TEST(ActionsIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& actions = GetActionsHandle(client);

    ASSERT_TRUE(true);
}

TEST(ActionsIntegration, EventInjection_Intent)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& actions = GetActionsHandle(client);

    // Subscribe to event
    bool event_received = false;
    uint64_t received_intent_id = 0;
    auto subscription = actions.OnIntent([&event_received, &received_intent_id](const IntentPayload& payload, bool cancelled) {
        event_received = true;
        received_intent_id = payload.intentId;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "actions.onIntent", "params": {"intentId": 2, "intent": {"action": "play"}}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_intent_id, 2u);
    // TODO: Add assertion for intent
}

} // namespace test
} // namespace actions
} // namespace core
} // namespace firebolt
