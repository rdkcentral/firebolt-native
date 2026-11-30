/*
 * Integration test for core path using WebSocket transport
 */

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "firebolt/IFireboltTextTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Localization.h"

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
        if (method == "localization.timeZone") {
            receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", id}, {"result", "America/New_York"}}.dump());
        } else if (method == "localization.onTimeZoneChanged") {
            subscriptionId = id;
            receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", id}, {"result", nlohmann::json::object()}}.dump());
        }
        return true;
    }
    void onMessageReceived(std::function<void(const std::string&)> callback) override {
        receiver = std::move(callback);
    }
    void disconnect() override {}

    void emitTimeZoneChanged(const std::string& newTimeZone) {
        receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", subscriptionId}, {"result", newTimeZone}}.dump());
    }

    std::function<void(const std::string&)> receiver;
    uint64_t subscriptionId = 0;
};

} // namespace

TEST(LocalizationIntegration, Instantiation)
{
    auto transport = std::make_shared<MockWebSocketDevice>();
    firebolt::core::FireboltClient client(transport);
    firebolt::core::localization::Localization localization(client);
    ASSERT_TRUE(true);
}

TEST(LocalizationIntegration, EventInjection_TimeZoneChanged)
{
    auto transport = std::make_shared<MockWebSocketDevice>();
    firebolt::core::FireboltClient client(transport);
    firebolt::core::localization::Localization localization(client);

    // Subscribe to event
    bool event_received = false;
    std::string received_tz;
    auto subscription = localization.OnTimeZoneChanged([&event_received, &received_tz](const std::string& payload) {
        event_received = true;
        received_tz = payload;
    });

    // Emit event
    transport->emitTimeZoneChanged("America/Los_Angeles");

    ASSERT_TRUE(event_received);
    EXPECT_EQ(received_tz, "America/Los_Angeles");
}
