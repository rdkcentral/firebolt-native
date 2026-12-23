/*
 * Unit tests for FireboltClient constructed with an IFireboltBufferTransport.
 * Verifies the protobuf envelope codec and JSON-RPC routing behave identically
 * to the text transport path. Requires Eyil protocol headers.
 */

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "firebolt/IFireboltBufferTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Lifecycle.h"
#include "rpc.pb.h"
#include "core.pb.h"

namespace {

class MockBufferTransport : public firebolt::IFireboltBufferTransport {
public:
    bool open() override { return true; }
    bool isConnected() override { return true; }
    void onConnectionStatusChanged(
        std::function<void(bool, const std::string&)>) override {}
    bool send(const std::vector<uint8_t>& data) override {
        sent.push_back(data);
        return true;
    }
    void onMessageReceived(std::function<void(const std::vector<uint8_t>&)> callback) override {
        receiver = std::move(callback);
    }
    void disconnect() override {}

    std::vector<std::vector<uint8_t>> sent;
    std::function<void(const std::vector<uint8_t>&)> receiver;
};

std::vector<uint8_t> MakeResponse(uint64_t requestId, RpcStatus status, const std::string& coreJson) {
    // Helper builds the RpcResponse envelope the device side would send back
    RpcResponse response;
    response.set_request_id(requestId);
    response.set_service(RPC_SERVICE_CORE);
    response.set_schema_version(1);
    response.set_status(status);
    response.set_payload(coreJson);
    std::string bytes;
    response.SerializeToString(&bytes);
    return std::vector<uint8_t>(bytes.begin(), bytes.end());
}

CoreRequest SentCoreRequest(const MockBufferTransport& transport, size_t index) {
    RpcRequest envelope;
    envelope.ParseFromArray(transport.sent[index].data(),
                            static_cast<int>(transport.sent[index].size()));
    CoreRequest core;
    core.ParseFromString(envelope.payload());
    return core;
}

uint64_t SentEnvelopeRequestId(const MockBufferTransport& transport, size_t index) {
    RpcRequest envelope;
    envelope.ParseFromArray(transport.sent[index].data(),
                            static_cast<int>(transport.sent[index].size()));
    return envelope.request_id();
}

} // namespace

TEST(UnifiedClientBufferTest, SendWrapsJsonRpcInEnvelopeAndDeliversResponse) {
    auto transport = std::make_shared<MockBufferTransport>();
    firebolt::core::FireboltClient client(transport);
    ASSERT_TRUE(transport->receiver);

    auto operation = client.Send("device.name", "{}");
    ASSERT_EQ(transport->sent.size(), 1u);

    RpcRequest envelope;
    ASSERT_TRUE(envelope.ParseFromArray(transport->sent[0].data(),
                                        static_cast<int>(transport->sent[0].size())));
    EXPECT_EQ(envelope.request_id(), 1u);
    EXPECT_EQ(envelope.service(), RPC_SERVICE_CORE);

    CoreRequest core;
    ASSERT_TRUE(core.ParseFromString(envelope.payload()));
    EXPECT_EQ(core.id(), 1);
    EXPECT_EQ(core.method(), "device.name");
    EXPECT_EQ(core.params(), "{}");

    CoreResponse response;
    response.set_id(core.id());
    response.set_result("\"Living Room\"");
    std::string corePayload;
    response.SerializeToString(&corePayload);
    transport->receiver(MakeResponse(envelope.request_id(), RPC_STATUS_OK, corePayload));

    EXPECT_TRUE(operation.IsCompleted());
    auto json = nlohmann::json::parse(operation.Get(std::chrono::milliseconds(100)));
    EXPECT_EQ(json["result"], "Living Room");
}

TEST(UnifiedClientBufferTest, NonOkStatusCompletesOperationWithError) {
    auto transport = std::make_shared<MockBufferTransport>();
    firebolt::core::FireboltClient client(transport);

    auto operation = client.Send("device.name", "{}");
    ASSERT_EQ(transport->sent.size(), 1u);

    transport->receiver(MakeResponse(SentEnvelopeRequestId(*transport, 0), RPC_STATUS_INTERNAL, ""));

    EXPECT_TRUE(operation.IsCompleted());
    auto json = nlohmann::json::parse(operation.Get(std::chrono::milliseconds(100)));
    EXPECT_EQ(json["id"], 1);
    EXPECT_EQ(json["error"]["code"], -32000);
}

TEST(UnifiedClientBufferTest, MalformedEnvelopeIsDropped) {
    auto transport = std::make_shared<MockBufferTransport>();
    firebolt::core::FireboltClient client(transport);

    auto operation = client.Send("device.name", "{}");
    ASSERT_EQ(transport->sent.size(), 1u);

    std::vector<uint8_t> garbage = {0xFF, 0xFF, 0xFF, 0xFF};
    transport->receiver(garbage);

    EXPECT_FALSE(operation.IsCompleted());
}

TEST(UnifiedClientBufferTest, SubscribeSendsListenEnvelopeAndDeliversEvents) {
    auto transport = std::make_shared<MockBufferTransport>();
    firebolt::core::FireboltClient client(transport);

    std::vector<std::string> events;
    auto subscription = client.Subscribe("lifecycle.onStateChanged",
        [&events](const std::string& json) { events.push_back(json); });
    ASSERT_TRUE(subscription.IsActive());
    ASSERT_EQ(transport->sent.size(), 1u);

    auto core = SentCoreRequest(*transport, 0);
    EXPECT_EQ(core.method(), "lifecycle.onStateChanged");
    EXPECT_EQ(core.params(), R"({"listen":true})");

    // Event notification carries the subscription request ID and params payload
    CoreResponse event;
    event.set_id(core.id());
    event.set_params(nlohmann::json{{"state", "BACKGROUND"}}.dump());
    std::string corePayload;
    event.SerializeToString(&corePayload);
    transport->receiver(MakeResponse(SentEnvelopeRequestId(*transport, 0), RPC_STATUS_OK, corePayload));

    ASSERT_EQ(events.size(), 1u);
    auto json = nlohmann::json::parse(events[0]);
    EXPECT_EQ(json["id"], core.id());
    EXPECT_EQ(json["params"]["state"], "BACKGROUND");
}

TEST(UnifiedClientBufferTest, UnsubscribeSendsListenFalseEnvelope) {
    auto transport = std::make_shared<MockBufferTransport>();
    firebolt::core::FireboltClient client(transport);

    auto subscription = client.Subscribe("device.onNameChanged", [](const std::string&) {});
    ASSERT_TRUE(subscription.IsActive());
    ASSERT_EQ(transport->sent.size(), 1u);

    ASSERT_TRUE(subscription.Unsubscribe());
    ASSERT_EQ(transport->sent.size(), 2u);

    auto core = SentCoreRequest(*transport, 1);
    EXPECT_EQ(core.method(), "device.onNameChanged");
    EXPECT_EQ(core.params(), R"({"listen":false})");
}

TEST(UnifiedClientBufferTest, SubscriptionErrorResponseCancelsListeners) {
    auto transport = std::make_shared<MockBufferTransport>();
    firebolt::core::FireboltClient client(transport);

    bool gotCancelled = false;
    auto subscription = client.Subscribe("device.onNameChanged",
        [&gotCancelled](const std::string& json) {
            if (json.empty()) {
                gotCancelled = true;
            }
        });
    ASSERT_TRUE(subscription.IsActive());
    ASSERT_EQ(transport->sent.size(), 1u);

    // Gateway rejects the subscribe request -> listeners receive cancelled=true
    // (delivered as an empty JSON payload by the EventRegistry)
    transport->receiver(MakeResponse(SentEnvelopeRequestId(*transport, 0), RPC_STATUS_INTERNAL, ""));

    EXPECT_TRUE(gotCancelled);
    EXPECT_FALSE(subscription.IsActive());
}

TEST(UnifiedClientBufferTest, LifecycleStateWriteReadRoundTrips) {
    firebolt::core::lifecycle::LifecycleState source;
    source.state = "FOREGROUND";
    firebolt::common::FireboltObject object;
    source.write(object);

    firebolt::core::lifecycle::LifecycleState target;
    target.read(object);
    EXPECT_EQ(target.state, "FOREGROUND");
}

TEST(UnifiedClientBufferTest, LifecycleInterfaceUsesCoreMethodNames) {
    auto transport = std::make_shared<MockBufferTransport>();
    firebolt::core::FireboltClient client(transport);

    auto& lifecycle = firebolt::core::lifecycle::LifecycleInterface(client);
    auto operation = lifecycle.GetLifecycleState();
    auto subscription = lifecycle.OnStateChanged([](const firebolt::core::lifecycle::LifecycleState&) {});

    ASSERT_EQ(transport->sent.size(), 2u);
    EXPECT_EQ(SentCoreRequest(*transport, 0).method(), "lifecycle.state");
    EXPECT_EQ(SentCoreRequest(*transport, 1).method(), "lifecycle.onStateChanged");
    EXPECT_TRUE(subscription.IsActive());
    (void)operation;
}
