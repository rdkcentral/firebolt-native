/*
 * Integration test for core path using WebSocket transport
 */

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "firebolt/IFireboltTextTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/VideoOutput.h"

namespace {

// Mock WebSocket device for testing: replies to requests and emits events
class MockWebSocketDevice : public firebolt::IFireboltTextTransport {
public:
    bool open() override { return true; }
    bool isConnected() override { return true; }
    void onConnectionStatusChanged(std::function<void(bool, const std::string&)>) override {}
    bool send(const std::string& message) override {
        auto request = nlohmann::json::parse(message);
        const auto id = request["id"].get<uint64_t>();
        const auto method = request["method"].get<std::string>();
        if (method == "videooutput.resolution") {
            receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", id}, {"result", {{"width", 1920}, {"height", 1080}}}}.dump());
        } else if (method == "videooutput.hdcp") {
            receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", id}, {"result", "hdcp2.2"}}.dump());
        } else if (method == "videooutput.onResolutionChanged") {
            resolutionSubId = id;
            receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", id}, {"result", nlohmann::json::object()}}.dump());
        } else if (method == "videooutput.onHdcpChanged") {
            hdcpSubId = id;
            receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", id}, {"result", nlohmann::json::object()}}.dump());
        }
        return true;
    }
    void onMessageReceived(std::function<void(const std::string&)> callback) override {
        receiver = std::move(callback);
    }
    void disconnect() override {}

    void emitResolutionChanged(const std::string& resolution) {
        receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", resolutionSubId}, {"result", resolution}}.dump());
    }

    void emitHdcpChanged(const std::string& hdcp) {
        receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", hdcpSubId}, {"result", hdcp}}.dump());
    }

    std::function<void(const std::string&)> receiver;
    uint64_t resolutionSubId = 0;
    uint64_t hdcpSubId = 0;
};

} // namespace

TEST(VideoOutputIntegration, Instantiation)
{
    auto transport = std::make_shared<MockWebSocketDevice>();
    firebolt::core::FireboltClient client(transport);
    firebolt::core::videooutput::VideoOutput videooutput(client);
    ASSERT_TRUE(true);
}

TEST(VideoOutputIntegration, EventInjection_ResolutionChanged)
{
    auto transport = std::make_shared<MockWebSocketDevice>();
    firebolt::core::FireboltClient client(transport);
    firebolt::core::videooutput::VideoOutput videooutput(client);

    // Subscribe to event
    bool event_received = false;
    std::string received_resolution;
    auto subscription = videooutput.OnResolutionChanged([&event_received, &received_resolution](const std::string& payload) {
        event_received = true;
        received_resolution = payload;
    });

    // Emit event
    transport->emitResolutionChanged("3840x2160");

    ASSERT_TRUE(event_received);
    EXPECT_EQ(received_resolution, "3840x2160");
}

TEST(VideoOutputIntegration, EventInjection_HdcpChanged)
{
    auto transport = std::make_shared<MockWebSocketDevice>();
    firebolt::core::FireboltClient client(transport);
    firebolt::core::videooutput::VideoOutput videooutput(client);

    // Subscribe to event
    bool event_received = false;
    std::string received_hdcp;
    auto subscription = videooutput.OnHdcpChanged([&event_received, &received_hdcp](const std::string& payload) {
        event_received = true;
        received_hdcp = payload;
    });

    // Emit event
    transport->emitHdcpChanged("hdcp1.4");

    ASSERT_TRUE(event_received);
    EXPECT_EQ(received_hdcp, "hdcp1.4");
}
