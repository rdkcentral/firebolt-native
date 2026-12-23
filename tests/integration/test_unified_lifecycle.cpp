/*
 * Integration tests for transport parity: the same core module surface must
 * behave identically whether FireboltClient wraps a text transport or a
 * buffer (protobuf envelope) transport. Requires Eyil protocol headers.
 */

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "firebolt/IFireboltBufferTransport.h"
#include "firebolt/IFireboltTextTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Lifecycle.h"
#include "rpc.pb.h"
#include "core.pb.h"

namespace {

const char* kStateChanged = "BACKGROUND";

// Text device: replies to requests and emits events with the subscription id.
class TextDevice : public firebolt::IFireboltTextTransport {
public:
    bool open() override { return true; }
    bool isConnected() override { return true; }
    void onConnectionStatusChanged(std::function<void(bool, const std::string&)>) override {}
    bool send(const std::string& message) override {
        auto request = nlohmann::json::parse(message);
        const auto id = request["id"].get<uint64_t>();
        const auto method = request["method"].get<std::string>();
        if (method == "lifecycle.state") {
            receiver(nlohmann::json{{"id", id}, {"result", {{"state", "FOREGROUND"}}}}.dump());
        } else if (method == "lifecycle.onStateChanged") {
            subscriptionId = id;
        }
        return true;
    }
    void onMessageReceived(std::function<void(const std::string&)> callback) override {
        receiver = std::move(callback);
    }
    void disconnect() override {}

    void emitStateChanged() {
        // Events use the subscription request ID but don't have result/error
        receiver(nlohmann::json{{"id", subscriptionId}, {"params", {{"state", kStateChanged}}}}.dump());
    }

    std::function<void(const std::string&)> receiver;
    uint64_t subscriptionId = 0;
};

// Buffer device: decodes the RpcRequest envelope and answers with RpcResponse.
class BufferDevice : public firebolt::IFireboltBufferTransport {
public:
    bool open() override { return true; }
    bool isConnected() override { return true; }
    void onConnectionStatusChanged(std::function<void(bool, const std::string&)>) override {}
    bool send(const std::vector<uint8_t>& data) override {
        RpcRequest envelope;
        envelope.ParseFromArray(data.data(), static_cast<int>(data.size()));
        CoreRequest core;
        core.ParseFromString(envelope.payload());
        if (core.method() == "lifecycle.state") {
            CoreResponse response;
            response.set_id(core.id());
            response.set_result(nlohmann::json{{"state", "FOREGROUND"}}.dump());
            deliver(envelope.request_id(), response);
        } else if (core.method() == "lifecycle.onStateChanged") {
            subscriptionRequestId = envelope.request_id();
        }
        return true;
    }
    void onMessageReceived(std::function<void(const std::vector<uint8_t>&)> callback) override {
        receiver = std::move(callback);
    }
    void disconnect() override {}

    void emitStateChanged() {
        // Events use the subscription request ID but don't have result/error
        CoreResponse event;
        event.set_id(subscriptionRequestId);
        event.set_params(nlohmann::json{{"state", kStateChanged}}.dump());
        deliver(subscriptionRequestId, event);
    }

    std::function<void(const std::vector<uint8_t>&)> receiver;
    uint64_t subscriptionRequestId = 0;

private:
    void deliver(uint64_t requestId, const CoreResponse& core) {
        std::string corePayload;
        core.SerializeToString(&corePayload);
        RpcResponse response;
        response.set_request_id(requestId);
        response.set_service(RPC_SERVICE_CORE);
        response.set_schema_version(1);
        response.set_status(RPC_STATUS_OK);
        response.set_payload(corePayload);
        std::string bytes;
        response.SerializeToString(&bytes);
        receiver(std::vector<uint8_t>(bytes.begin(), bytes.end()));
    }
};

} // namespace

TEST(UnifiedLifecycleIntegration, LifecycleStateRequestThroughTextDevice) {
    auto device = std::make_shared<TextDevice>();
    firebolt::core::FireboltClient client(device);
    firebolt::core::lifecycle::Lifecycle lifecycle(client);

    auto operation = lifecycle.GetLifecycleState();
    auto state = operation.Get(std::chrono::milliseconds(100));
    EXPECT_EQ(state.state, "FOREGROUND");
}

TEST(UnifiedLifecycleIntegration, LifecycleStateRequestThroughBufferDevice) {
    auto device = std::make_shared<BufferDevice>();
    firebolt::core::FireboltClient client(device);
    firebolt::core::lifecycle::Lifecycle lifecycle(client);

    auto operation = lifecycle.GetLifecycleState();
    auto state = operation.Get(std::chrono::milliseconds(100));
    EXPECT_EQ(state.state, "FOREGROUND");
}

TEST(UnifiedLifecycleIntegration, LifecycleStateResponseMatchesAcrossTransports) {
    auto textDevice = std::make_shared<TextDevice>();
    firebolt::core::FireboltClient textClient(textDevice);
    auto textResponse = textClient.Send("lifecycle.state", "{}").Get(std::chrono::milliseconds(100));

    auto bufferDevice = std::make_shared<BufferDevice>();
    firebolt::core::FireboltClient bufferClient(bufferDevice);
    auto bufferResponse = bufferClient.Send("lifecycle.state", "{}").Get(std::chrono::milliseconds(100));

    // Both transports deliver the same logical JSON-RPC response
    ASSERT_FALSE(textResponse.empty());
    ASSERT_FALSE(bufferResponse.empty());
    EXPECT_EQ(nlohmann::json::parse(textResponse), nlohmann::json::parse(bufferResponse));
}

TEST(UnifiedLifecycleIntegration, EventDeliveryMatchesAcrossTransports) {
    // Subscribe at the client level so the raw JSON-RPC event payloads can be compared
    auto textDevice = std::make_shared<TextDevice>();
    firebolt::core::FireboltClient textClient(textDevice);
    std::vector<std::string> textEvents;
    auto textSub = textClient.Subscribe("lifecycle.onStateChanged",
        [&textEvents](const std::string& json) { textEvents.push_back(json); });
    textDevice->emitStateChanged();

    auto bufferDevice = std::make_shared<BufferDevice>();
    firebolt::core::FireboltClient bufferClient(bufferDevice);
    std::vector<std::string> bufferEvents;
    auto bufferSub = bufferClient.Subscribe("lifecycle.onStateChanged",
        [&bufferEvents](const std::string& json) { bufferEvents.push_back(json); });
    bufferDevice->emitStateChanged();

    ASSERT_EQ(textEvents.size(), 1u);
    ASSERT_EQ(bufferEvents.size(), 1u);
    EXPECT_EQ(nlohmann::json::parse(textEvents[0]), nlohmann::json::parse(bufferEvents[0]));
    EXPECT_EQ(nlohmann::json::parse(bufferEvents[0])["params"]["state"], kStateChanged);
}
