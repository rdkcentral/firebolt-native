/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Network.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace network {
namespace test {

TEST(NetworkIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& network = GetNetworkHandle(client);

    ASSERT_TRUE(true);
}

TEST(NetworkIntegration, EventInjection_ConnectedChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& network = GetNetworkHandle(client);

    // Subscribe to event
    bool event_received = false;
    bool received_payload;
    auto subscription = network.OnConnectedChanged([&event_received, &received_payload](const bool& payload, bool cancelled) {
        event_received = true;
        received_payload = payload;
    });

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "network.onConnectedChanged", "params": false})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, false);
}

} // namespace test
} // namespace network
} // namespace core
} // namespace firebolt
