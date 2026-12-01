/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/VideoOutput.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace videooutput {
namespace test {

TEST(VideoOutputIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    VideoOutput videooutput(client);

    ASSERT_TRUE(true);
}

TEST(VideoOutputIntegration, EventInjection_ResolutionChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    VideoOutput videooutput(client);

    // Subscribe to event
    bool event_received = false;
    VideoResolution received_payload;
    auto subscription = videooutput.OnResolutionChanged([&event_received, &received_payload](const VideoResolution& payload, bool cancelled) {
        if (!cancelled) {
            event_received = true;
            received_payload = payload;
        }
    });

    ASSERT_TRUE(subscription.IsValid());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "videooutput.onResolutionChanged", "params": {"width": 1920, "height": 1080}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload.width, 1920);
    ASSERT_EQ(received_payload.height, 1080);
}


TEST(VideoOutputIntegration, EventInjection_HdcpChanged)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    VideoOutput videooutput(client);

    // Subscribe to event
    bool event_received = false;
    HdcpType received_payload;
    auto subscription = videooutput.OnHdcpChanged([&event_received, &received_payload](const HdcpType& payload, bool cancelled) {
        if (!cancelled) {
            event_received = true;
            received_payload = payload;
        }
    });

    ASSERT_TRUE(subscription.IsValid());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({"method": "videooutput.onHdcpChanged", "params": "hdcp1.4"})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);
    ASSERT_EQ(received_payload, videooutput::HdcpType::Hdcp1_4);
}

} // namespace test
} // namespace videooutput
} // namespace core
} // namespace firebolt
