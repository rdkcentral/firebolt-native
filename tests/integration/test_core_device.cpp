/*
 * Integration test for core path using WebSocket transport
 */

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "firebolt/IFireboltTextTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Device.h"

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
        if (method == "device.name") {
            receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", id}, {"result", "TestDevice"}}.dump());
        } else if (method == "device.onNameChanged") {
            subscriptionId = id;
            receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", id}, {"result", nlohmann::json::object()}}.dump());
        }
        return true;
    }
    void onMessageReceived(std::function<void(const std::string&)> callback) override {
        receiver = std::move(callback);
    }
    void disconnect() override {}

    void emitNameChanged(const std::string& newName) {
        receiver(nlohmann::json{{"jsonrpc", "2.0"}, {"id", subscriptionId}, {"result", newName}}.dump());
    }

    std::function<void(const std::string&)> receiver;
    uint64_t subscriptionId = 0;
};

} // namespace

TEST(DeviceIntegration, Instantiation)
{
    auto transport = std::make_shared<MockWebSocketDevice>();
    firebolt::core::FireboltClient client(transport);
    firebolt::core::device::Device device(client);
    ASSERT_TRUE(true);
}

TEST(DeviceIntegration, EventInjection_NameChanged)
{
    auto transport = std::make_shared<MockWebSocketDevice>();
    firebolt::core::FireboltClient client(transport);
    firebolt::core::device::Device device(client);

    // Subscribe to event
    bool event_received = false;
    std::string received_name;
    auto subscription = device.OnNameChanged([&event_received, &received_name](const std::string& payload) {
        event_received = true;
        received_name = payload;
    });

    // Emit event
    transport->emitNameChanged("NewDeviceName");

    ASSERT_TRUE(event_received);
    EXPECT_EQ(received_name, "NewDeviceName");
}
