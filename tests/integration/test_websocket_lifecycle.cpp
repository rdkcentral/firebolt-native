/*
 * Integration tests for the WebSocket transport lifecycle.
 * Uses a mock WebSocket device to test the full client flow.
 */

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "firebolt/IFireboltTextTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Lifecycle.h"

namespace {

const char* kLifecycleState = "FOREGROUND";
const char* kStateChanged = "BACKGROUND";

inline bool WaitFor(const std::function<bool()>& pred, std::chrono::milliseconds timeout = std::chrono::milliseconds(500)) {
    auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        if (pred()) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return pred();
}

// Mock WebSocket device for testing: replies to requests and emits events
class MockWebSocketDevice : public firebolt::IFireboltTextTransport {
public:
    bool open() override { return true; }
    bool isConnected() override { return true; }
    void onConnectionStatusChanged(std::function<void(bool, const std::string&)> callback) override {
        connectionCallback = std::move(callback);
    }
    bool send(const std::string& message) override {
        sentCount++;
        auto request = nlohmann::json::parse(message);
        const auto id = request["id"].get<uint64_t>();
        const auto method = request["method"].get<std::string>();
        if (method == holdMethod) {
            return true; // leave the request pending
        }
        if (method == "lifecycle.state") {
            receiver(nlohmann::json{{"id", id}, {"result", {{"state", kLifecycleState}}}}.dump());
        } else if (method == "lifecycle.onStateChanged") {
            subscriptionId = id;
            // Send success response for subscription
            receiver(nlohmann::json{{"id", id}, {"result", {}}}.dump());
        }
        return true;
    }
    void onMessageReceived(std::function<void(const std::string&)> callback) override {
        receiver = std::move(callback);
    }
    void disconnect() override {}

    void emitStateChanged() {
        receiver(nlohmann::json{{"method", "lifecycle.onStateChanged"}, {"params", {{"state", kStateChanged}}}}.dump());
    }

    void simulateDisconnect() {
        if (connectionCallback) {
            connectionCallback(false, "link lost");
        }
    }

    std::function<void(const std::string&)> receiver;
    std::function<void(bool, const std::string&)> connectionCallback;
    uint64_t subscriptionId = 0;
    std::atomic<int> sentCount{0};
    std::string holdMethod;
};

} // namespace

TEST(WebSocketLifecycleIntegration, GetLifecycleStateThroughMockDevice) {
    auto device = std::make_shared<MockWebSocketDevice>();
    firebolt::core::FireboltClient client(device);
    firebolt::core::lifecycle::Lifecycle lifecycle(client);

    auto result = lifecycle.GetLifecycleState().Get(std::chrono::milliseconds(100));

    EXPECT_EQ(result.state, kLifecycleState);
}

TEST(WebSocketLifecycleIntegration, OnStateChangedDeliversEventsThroughMockDevice) {
    auto device = std::make_shared<MockWebSocketDevice>();
    firebolt::core::FireboltClient client(device);
    firebolt::core::lifecycle::Lifecycle lifecycle(client);

    std::vector<std::string> events;
    auto subscription = lifecycle.OnStateChanged([&events](const auto& state) {
        events.push_back(state.state);
    });
    device->emitStateChanged();

    ASSERT_TRUE(WaitFor([&] { return events.size() == 1u; }));
    EXPECT_EQ(events[0], kStateChanged);
}

TEST(WebSocketLifecycleIntegration, DisconnectFailsPendingOperation) {
    auto device = std::make_shared<MockWebSocketDevice>();
    device->holdMethod = "test.pending";
    firebolt::core::FireboltClient client(device);

    auto op = client.Send("test.pending", "{}");
    ASSERT_TRUE(WaitFor([&] { return device->sentCount.load() == 1; }));
    ASSERT_FALSE(op.IsCompleted());

    device->simulateDisconnect();

    auto response = op.Get(std::chrono::milliseconds(500));
    EXPECT_TRUE(op.IsCompleted());
    EXPECT_NE(response.find("\"error\""), std::string::npos);
}

TEST(WebSocketLifecycleIntegration, ShutdownFailsPendingAndRejectsNewSend) {
    auto device = std::make_shared<MockWebSocketDevice>();
    device->holdMethod = "test.pending";
    firebolt::core::FireboltClient client(device);

    auto pending = client.Send("test.pending", "{}");
    ASSERT_TRUE(WaitFor([&] { return device->sentCount.load() == 1; }));

    client.shutdown();

    EXPECT_NE(pending.Get(std::chrono::milliseconds(500)).find("\"error\""), std::string::npos);

    int sentAtShutdown = device->sentCount.load();
    auto late = client.Send("test.late", "{}");
    EXPECT_TRUE(late.IsCompleted());
    EXPECT_NE(late.Get(std::chrono::milliseconds(100)).find("\"error\""), std::string::npos);
    EXPECT_EQ(device->sentCount.load(), sentAtShutdown);
}

TEST(WebSocketLifecycleIntegration, SubscriptionCancelledOnDisconnect) {
    auto device = std::make_shared<MockWebSocketDevice>();
    firebolt::core::FireboltClient client(device);

    // Platform-initiated cancellation delivers an empty message to listeners.
    bool cancelled = false;
    auto subscription = client.Subscribe("lifecycle.onStateChanged",
        [&](const std::string& message) {
            if (message.empty()) {
                cancelled = true;
            }
        });
    ASSERT_TRUE(WaitFor([&] { return device->sentCount.load() > 0; }));

    device->simulateDisconnect();

    EXPECT_TRUE(WaitFor([&] { return cancelled; }));
    EXPECT_FALSE(subscription.IsActive());
}
