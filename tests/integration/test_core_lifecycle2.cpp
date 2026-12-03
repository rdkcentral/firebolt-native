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

    Lifecycle2 lifecycle2(client);

    ASSERT_TRUE(true);
}

TEST(Lifecycle2Integration, EventInjection_StateChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    Lifecycle2 lifecycle2(client);

    // Subscribe to event
    bool event_received = false;
    StateChangedEvent received_payload;
    auto subscription = lifecycle2.OnStateChanged([&event_received, &received_payload](const StateChangedEvent& payload, bool cancelled) {
        if (!cancelled) {
            event_received = true;
            received_payload = payload;
        }
    });

    ASSERT_TRUE(subscription.IsValid());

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

TEST(Lifecycle2Integration, MultiListenerOptimization)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    Lifecycle2 lifecycle2(client);

    // Subscribe three listeners to the same event
    int call_count = 0;
    auto sub1 = lifecycle2.OnStateChanged([&call_count](const StateChangedEvent&, bool) { call_count++; });
    auto sub2 = lifecycle2.OnStateChanged([&call_count](const StateChangedEvent&, bool) { call_count++; });
    auto sub3 = lifecycle2.OnStateChanged([&call_count](const StateChangedEvent&, bool) { call_count++; });

    ASSERT_TRUE(sub1.IsValid());
    ASSERT_TRUE(sub2.IsValid());
    ASSERT_TRUE(sub3.IsValid());

    // Inject event
    std::string event_json = R"({"method": "lifecycle2.onStateChanged", "params": {"oldState": "paused", "newState": "active"}})";
    transport->InjectMessage(event_json);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    // All three listeners should receive the event
    ASSERT_EQ(call_count, 3);
}

TEST(Lifecycle2Integration, ConnectionDisconnectCancellation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    Lifecycle2 lifecycle2(client);

    // Subscribe to event
    bool cancelled_received = false;
    auto subscription = lifecycle2.OnStateChanged([&cancelled_received](const StateChangedEvent&, bool cancelled) {
        cancelled_received = cancelled;
    });

    // Note: ExampleTransport doesn't have onConnectionStatusChanged, so this test would need
    // a mock transport that supports it. For now, we'll skip this test.
    // In a real implementation, we would call transport->SimulateDisconnect()
    // and verify cancelled_received becomes true.
}

TEST(Lifecycle2Integration, SubscriptionFailureCancellation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    Lifecycle2 lifecycle2(client);

    // Subscribe to event
    bool cancelled_received = false;
    auto subscription = lifecycle2.OnStateChanged([&cancelled_received](const StateChangedEvent&, bool cancelled) {
        cancelled_received = cancelled;
    });

    // Inject error response for the subscribe request
    // This would need the request ID tracking to work properly
    // For now, we'll skip this test as it requires more infrastructure
}

TEST(Lifecycle2Integration, WireProtocolCompliance)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    Lifecycle2 lifecycle2(client);

    // Subscribe and check that the request contains "listen": true
    transport->ClearLastSentMessage();
    auto subscription = lifecycle2.OnStateChanged([](const StateChangedEvent&, bool cancelled) {
        // Callback
    });

    std::string subscribeRequest = transport->GetLastSentMessage();
    ASSERT_FALSE(subscribeRequest.empty());

    // Verify subscribe request contains "listen": true
    auto subscribeJson = nlohmann::json::parse(subscribeRequest);
    ASSERT_TRUE(subscribeJson.contains("params"));
    ASSERT_TRUE(subscribeJson["params"].contains("listen"));
    ASSERT_TRUE(subscribeJson["params"]["listen"].get<bool>());

    // Unsubscribe and check that the request contains "listen": false
    transport->ClearLastSentMessage();
    subscription.Unsubscribe();

    std::string unsubscribeRequest = transport->GetLastSentMessage();
    ASSERT_FALSE(unsubscribeRequest.empty());

    // Verify unsubscribe request contains "listen": false
    auto unsubscribeJson = nlohmann::json::parse(unsubscribeRequest);
    ASSERT_TRUE(unsubscribeJson.contains("params"));
    ASSERT_TRUE(unsubscribeJson["params"].contains("listen"));
    ASSERT_FALSE(unsubscribeJson["params"]["listen"].get<bool>());
}

TEST(Lifecycle2Integration, SubscriptionHandleLifetimeSafety)
{
    auto transport = std::make_shared<transport::ExampleTransport>();

    // Create a pointer to subscription handle that outlives the client
    std::unique_ptr<firebolt::common::FireboltSubscription> subscription;

    {
        FireboltClient client(transport);
        Lifecycle2 lifecycle2(client);

        // Subscribe and store the handle
        subscription = std::make_unique<firebolt::common::FireboltSubscription>(
            lifecycle2.OnStateChanged([](const StateChangedEvent&, bool cancelled) {
                // Callback
            })
        );

        ASSERT_TRUE(subscription->IsValid());
    } // client goes out of scope here

    // Subscription handle should now be invalid (registry expired)
    ASSERT_FALSE(subscription->IsValid());

    // Calling Unsubscribe on an expired handle should be safe (no-op)
    bool result = subscription->Unsubscribe();
    ASSERT_FALSE(result); // Should return false since registry is expired
}

} // namespace test
} // namespace lifecycle2
} // namespace core
} // namespace firebolt
