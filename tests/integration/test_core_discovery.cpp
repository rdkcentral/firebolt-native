/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Discovery.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace discovery {
namespace test {

TEST(DiscoveryIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& discovery = GetDiscoveryHandle(client);

    ASSERT_TRUE(true);
}

TEST(DiscoveryIntegration, V1Watched)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& discovery = GetDiscoveryHandle(client);

    // Clear any previous messages
    transport->ClearLastSentMessage();

    // Create WatchedParams with V1 parameters only
    WatchedParams params;
    params.entityId = "entity-12345";
    params.progress = 0.75;

    // Call Watched
    auto operation = discovery.Watched(params);

    // Get the last sent message
    std::string sentMessage = transport->GetLastSentMessage();

    // Verify the message contains the V1 parameters
    ASSERT_TRUE(sentMessage.find("\"entityId\"") != std::string::npos);
    ASSERT_TRUE(sentMessage.find("\"entity-12345\"") != std::string::npos);
    ASSERT_TRUE(sentMessage.find("\"progress\"") != std::string::npos);
    ASSERT_TRUE(sentMessage.find("0.75") != std::string::npos);
}

TEST(DiscoveryIntegration, V2WatchedWithEntityType)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& discoveryV2 = GetDiscoveryV2Handle(client);

    // Clear any previous messages
    transport->ClearLastSentMessage();

    // Create WatchedParamsV2 with entityType
    WatchedParamsV2 params;
    params.entityId = "entity-12345";
    params.entityType = EntityType::Channel;
    params.progress = 0.75;

    // Call WatchedV2
    auto operation = discoveryV2.WatchedV2(params);

    // Get the last sent message
    std::string sentMessage = transport->GetLastSentMessage();

    // Verify the message contains entityType
    ASSERT_TRUE(sentMessage.find("\"entityId\"") != std::string::npos);
    ASSERT_TRUE(sentMessage.find("\"entity-12345\"") != std::string::npos);
    ASSERT_TRUE(sentMessage.find("\"entityType\"") != std::string::npos);
    ASSERT_TRUE(sentMessage.find("\"channel\"") != std::string::npos);
    ASSERT_TRUE(sentMessage.find("\"progress\"") != std::string::npos);
    ASSERT_TRUE(sentMessage.find("0.75") != std::string::npos);
}
} // namespace test
} // namespace discovery
} // namespace core
} // namespace firebolt
