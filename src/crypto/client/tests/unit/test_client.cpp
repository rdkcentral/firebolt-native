/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2026 RDK Management.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>

#include "MockTransport.h"

#include "firebolt/crypto/CryptoClient.h"
#include "firebolt/crypto/IFireboltCrypto.h"

#include "crypto.pb.h"
#include "rpc.pb.h"
#include "ProtocolVersion.h"

#include <chrono>
#include <condition_variable>
#include <memory>
#include <optional>
#include <thread>

namespace fc = firebolt::crypto;

namespace {

// Transport whose send() blocks until the test releases it, modelling the
// synchronous request/response behaviour of SecureTransport.
class GatedTransport : public MockBufferTransport {
public:
    bool send(const std::vector<uint8_t>& data) override {
        if (!MockBufferTransport::send(data)) return false;
        std::unique_lock<std::mutex> lock(m_gateMutex);
        m_gateCv.wait(lock, [this] { return m_permits > 0; });
        --m_permits;
        ++m_completed;
        return true;
    }

    void releaseSend() {
        {
            std::lock_guard<std::mutex> lock(m_gateMutex);
            ++m_permits;
        }
        m_gateCv.notify_all();
    }

    size_t completedSends() {
        std::lock_guard<std::mutex> lock(m_gateMutex);
        return m_completed;
    }

private:
    std::mutex m_gateMutex;
    std::condition_variable m_gateCv;
    int m_permits = 0;
    size_t m_completed = 0;
};

TEST(CryptoClient, ConstructionAndInterfaceRetrieval) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);

    auto crypto = client.getCryptoInterfaceV1();
    ASSERT_NE(crypto, nullptr);

    // Cached: same instance on subsequent calls.
    EXPECT_EQ(client.getCryptoInterfaceV1(), crypto);
}

TEST(CryptoClient, LoadKeySendsSerializedRequest) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    fc::LoadKeyRequest request;
    request.keyName = "key-locator-123";
    crypto->loadKey(request);

    auto sent = transport->sentRequests();
    ASSERT_EQ(sent.size(), 1u);

    // Requests go out wrapped in the shared RpcRequest envelope.
    RpcRequest envelope;
    ASSERT_TRUE(envelope.ParseFromArray(sent[0].data(), static_cast<int>(sent[0].size())));
    EXPECT_EQ(envelope.service(), RPC_SERVICE_CRYPTO);
    EXPECT_EQ(envelope.schema_version(), EYIL_RPC_SCHEMA_VERSION);
    EXPECT_NE(envelope.request_id(), 0u);

    ::CryptoRequest proto;
    ASSERT_TRUE(proto.ParseFromString(envelope.payload()));
    EXPECT_EQ(proto.operation(), ::CRYPTO_OPERATION_LOAD_KEY);
    EXPECT_EQ(proto.load_key().locator(), "key-locator-123");
}

TEST(CryptoClient, ResponseCompletesOperation) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    fc::LoadKeyRequest request;
    request.keyName = "key-locator-123";
    auto op = crypto->loadKey(request);

    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_NONE);
    response.mutable_load_key()->set_key_id(77);
    transport->deliverResponse(response);

    ASSERT_TRUE(op.isComplete());
    EXPECT_FALSE(op.getError().has_value());

    // Sync get() returns the serialized result payload.
    uint8_t buffer[64] = {};
    size_t size = sizeof(buffer);
    ASSERT_TRUE(op.get(buffer, &size, 1000));
    ::LoadKeyResponse payload;
    ASSERT_TRUE(payload.ParseFromArray(buffer, static_cast<int>(size)));
    EXPECT_EQ(payload.key_id(), 77u);
}

TEST(CryptoClient, TypedThenFiresOnCompletion) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});

    bool called = false;
    uint32_t keyId = 0;
    op.Then([&](const fc::LoadKeyResult& result) {
        called = true;
        keyId = result.keyId;
    });

    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_NONE);
    response.mutable_load_key()->set_key_id(55);
    transport->deliverResponse(response);

    EXPECT_TRUE(called);
    EXPECT_EQ(keyId, 55u);
}

TEST(CryptoClient, ErrorResponseSurfacesCryptoError) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{"missing-key", std::nullopt});

    bool errorCalled = false;
    fc::CryptoError error = fc::CryptoError::NONE;
    op.OnError([&](fc::CryptoError e) {
        errorCalled = true;
        error = e;
    });

    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_INVALID_KEY_NAME);
    response.mutable_load_key();
    transport->deliverResponse(response);

    EXPECT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::INVALID_KEY_NAME);
    EXPECT_TRUE(errorCalled);
    EXPECT_EQ(error, fc::CryptoError::INVALID_KEY_NAME);
}

TEST(CryptoClient, FailedOperationReleasesSuccessCallbacks) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});

    // The success callback captures the operation itself together with a
    // probe. If the impl retains the callback after a terminal failure, the
    // capture cycle keeps both alive forever.
    auto probe = std::make_shared<int>(42);
    std::weak_ptr<int> weakProbe = probe;
    op.Then([op, probe](const fc::LoadKeyResult&) {});
    probe.reset();

    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_INVALID_KEY_NAME);
    transport->deliverResponse(response);

    ASSERT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());

    // Drop the last external reference to the operation wrapper.
    op = fc::LoadKeyOperation();
    EXPECT_TRUE(weakProbe.expired());
}

TEST(CryptoClient, RpcEnvelopeErrorStatusMapsToCryptoError) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});
    transport->deliverResponse(::CryptoResponse{}, RPC_STATUS_INTERNAL);

    ASSERT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::OPERATION_FAILED);

    auto op2 = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});
    transport->deliverResponse(::CryptoResponse{}, RPC_STATUS_MALFORMED_REQUEST);

    ASSERT_TRUE(op2.isComplete());
    ASSERT_TRUE(op2.getError().has_value());
    EXPECT_EQ(*op2.getError(), fc::CryptoError::INVALID_PARAMETERS);
}

TEST(CryptoClient, NonCryptoServiceResponseIsIgnored) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});

    // A response for another service must not complete the crypto operation.
    RpcResponse foreign;
    foreign.set_request_id(1);
    foreign.set_service(RPC_SERVICE_CORE);
    foreign.set_schema_version(EYIL_RPC_SCHEMA_VERSION);
    foreign.set_status(RPC_STATUS_OK);
    const std::string wire = foreign.SerializeAsString();
    transport->deliver(std::vector<uint8_t>(wire.begin(), wire.end()));

    EXPECT_FALSE(op.isComplete());

    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_NONE);
    response.mutable_load_key()->set_key_id(9);
    transport->deliverResponse(response);
    ASSERT_TRUE(op.isComplete());
}

TEST(CryptoClient, ConcurrentDispatchCannotMisorderResponses) {
    auto transport = std::make_shared<GatedTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    std::optional<fc::LoadKeyOperation> opA;
    std::optional<fc::LoadKeyOperation> opB;

    // t1 dispatches first; its gated send holds the dispatch lock, so t2 can
    // only enqueue+send after t1's send returns.
    std::thread t1([&] {
        opA = crypto->loadKey(fc::LoadKeyRequest{"key-a", std::nullopt});
    });
    while (transport->sentRequests().empty()) std::this_thread::yield();

    std::thread t2([&] {
        opB = crypto->loadKey(fc::LoadKeyRequest{"key-b", std::nullopt});
    });

    // Give t2 every chance to (incorrectly) enqueue+send while t1 is blocked.
    // Serialization must keep it at one in-flight send.
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(transport->sentRequests().size(), 1u);

    transport->releaseSend();
    while (transport->sentRequests().size() < 2u) std::this_thread::yield();

    // Responses are matched FIFO; each op must get its own result.
    ::CryptoResponse respA;
    respA.set_error(::CRYPTO_ERROR_NONE);
    respA.mutable_load_key()->set_key_id(11);
    transport->deliverResponse(respA);

    transport->releaseSend();
    ::CryptoResponse respB;
    respB.set_error(::CRYPTO_ERROR_NONE);
    respB.mutable_load_key()->set_key_id(22);
    transport->deliverResponse(respB);

    t1.join();
    t2.join();

    ASSERT_TRUE(opA->isComplete());
    ASSERT_TRUE(opB->isComplete());
    uint8_t buf[64];
    size_t size = sizeof(buf);
    ASSERT_TRUE(opA->get(buf, &size, 1000));
    ::LoadKeyResponse payloadA;
    ASSERT_TRUE(payloadA.ParseFromArray(buf, static_cast<int>(size)));
    EXPECT_EQ(payloadA.key_id(), 11u);
    size = sizeof(buf);
    ASSERT_TRUE(opB->get(buf, &size, 1000));
    ::LoadKeyResponse payloadB;
    ASSERT_TRUE(payloadB.ParseFromArray(buf, static_cast<int>(size)));
    EXPECT_EQ(payloadB.key_id(), 22u);
}

TEST(CryptoClient, MismatchedSuccessPayloadFailsOperation) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    // Pending op is loadKey; a successful generate_random payload must not
    // complete it with a default LoadKeyResult.
    auto op = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});

    ::CryptoResponse wrong;
    wrong.set_error(::CRYPTO_ERROR_NONE);
    wrong.mutable_generate_random()->set_random_value("abc");
    transport->deliverResponse(wrong);

    ASSERT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::OPERATION_FAILED);

    // Same for a success response with no payload at all.
    auto op2 = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});
    transport->deliverResponse(::CryptoResponse{});

    ASSERT_TRUE(op2.isComplete());
    ASSERT_TRUE(op2.getError().has_value());
    EXPECT_EQ(*op2.getError(), fc::CryptoError::OPERATION_FAILED);
}

TEST(CryptoClient, RawThenRegisteredAfterSuccessFiresImmediately) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});

    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_NONE);
    response.mutable_load_key()->set_key_id(42);
    transport->deliverResponse(response);
    ASSERT_TRUE(op.isComplete());

    // Synchronous transports complete the op inside the call that created
    // it, so the raw-byte Then overload must fire for late registrations.
    bool called = false;
    size_t size = 0;
    op.Then([&](const uint8_t* data, size_t len) {
        called = true;
        size = len;
        ::LoadKeyResponse payload;
        EXPECT_TRUE(payload.ParseFromArray(data, static_cast<int>(len)));
        EXPECT_EQ(payload.key_id(), 42u);
    });
    EXPECT_TRUE(called);
    EXPECT_GT(size, 0u);
}

TEST(CryptoClient, OnErrorRegisteredAfterFailureFiresImmediately) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{"missing", std::nullopt});

    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_INVALID_KEY_NAME);
    response.mutable_load_key();
    transport->deliverResponse(response);
    ASSERT_TRUE(op.isComplete());

    bool called = false;
    fc::CryptoError error = fc::CryptoError::NONE;
    op.OnError([&](fc::CryptoError e) {
        called = true;
        error = e;
    });
    EXPECT_TRUE(called);
    EXPECT_EQ(error, fc::CryptoError::INVALID_KEY_NAME);
}

TEST(CryptoClient, OnErrorFiresWhenSendFailsBeforeHandleReturned) {
    auto transport = std::make_shared<MockBufferTransport>();
    transport->setConnected(false);
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    // send() fails inside dispatch, so the operation is already complete
    // with OPERATION_FAILED by the time the caller receives the handle.
    auto op = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});
    ASSERT_TRUE(op.isComplete());

    bool called = false;
    fc::CryptoError error = fc::CryptoError::NONE;
    op.OnError([&](fc::CryptoError e) {
        called = true;
        error = e;
    });
    EXPECT_TRUE(called);
    EXPECT_EQ(error, fc::CryptoError::OPERATION_FAILED);
}

TEST(CryptoClient, PendingOpsFailWhenClientDestroyed) {
    auto transport = std::make_shared<MockBufferTransport>();
    std::shared_ptr<fc::IFireboltCrypto> crypto;
    fc::LoadKeyOperation op;
    {
        fc::CryptoClient client(transport);
        crypto = client.getCryptoInterfaceV1();
        op = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});
        ASSERT_FALSE(op.isComplete());
    }

    // The interface is retained but the client is gone: the pending op must
    // fail rather than hang or complete against the destroyed client.
    ASSERT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::OPERATION_FAILED);

    // A late response must not resurrect or alter the failed operation.
    ::CryptoResponse late;
    late.set_error(::CRYPTO_ERROR_NONE);
    late.mutable_load_key()->set_key_id(1);
    transport->deliverResponse(late);
    EXPECT_TRUE(op.isComplete());
    EXPECT_EQ(*op.getError(), fc::CryptoError::OPERATION_FAILED);
}

TEST(CryptoClient, CorruptResponsePayloadConsumesPendingOp) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto opA = crypto->loadKey(fc::LoadKeyRequest{"key-a", std::nullopt});
    auto opB = crypto->loadKey(fc::LoadKeyRequest{"key-b", std::nullopt});

    // RPC envelope is valid but the CryptoResponse payload is not parseable.
    RpcResponse corrupt;
    corrupt.set_request_id(1);
    corrupt.set_service(RPC_SERVICE_CRYPTO);
    corrupt.set_schema_version(EYIL_RPC_SCHEMA_VERSION);
    corrupt.set_status(RPC_STATUS_OK);
    corrupt.set_payload("\x08", 1);  // truncated varint field: unparseable
    const std::string wire = corrupt.SerializeAsString();
    transport->deliver(std::vector<uint8_t>(wire.begin(), wire.end()));

    // The corrupt response belongs to opA (FIFO): it fails rather than
    // hanging, and must not shift opB's correlation.
    ASSERT_TRUE(opA.isComplete());
    ASSERT_TRUE(opA.getError().has_value());
    EXPECT_EQ(*opA.getError(), fc::CryptoError::OPERATION_FAILED);
    EXPECT_FALSE(opB.isComplete());

    ::CryptoResponse responseB;
    responseB.set_error(::CRYPTO_ERROR_NONE);
    responseB.mutable_load_key()->set_key_id(77);
    transport->deliverResponse(responseB);

    ASSERT_TRUE(opB.isComplete());
    EXPECT_FALSE(opB.getError().has_value());
    uint8_t buf[64];
    size_t size = sizeof(buf);
    ASSERT_TRUE(opB.get(buf, &size, 1000));
    ::LoadKeyResponse payload;
    ASSERT_TRUE(payload.ParseFromArray(buf, static_cast<int>(size)));
    EXPECT_EQ(payload.key_id(), 77u);
}

TEST(CryptoClient, TaggedRequestIdsCorrelateOutOfOrderResponses) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto opA = crypto->loadKey(fc::LoadKeyRequest{"key-a", std::nullopt});
    auto opB = crypto->loadKey(fc::LoadKeyRequest{"key-b", std::nullopt});

    // Recover the tagged request ids the client put on the wire.
    auto sent = transport->sentRequests();
    ASSERT_EQ(sent.size(), 2u);
    uint64_t idA = 0, idB = 0;
    for (size_t i = 0; i < sent.size(); ++i) {
        RpcRequest envelope;
        ASSERT_TRUE(envelope.ParseFromArray(sent[i].data(), static_cast<int>(sent[i].size())));
        if (i == 0) idA = envelope.request_id(); else idB = envelope.request_id();
    }
    ASSERT_NE(idA, idB);
    EXPECT_TRUE(idA & (1ULL << 63));
    EXPECT_TRUE(idB & (1ULL << 63));

    // Responses arrive in reverse order; each must reach its own operation.
    ::CryptoResponse respB;
    respB.set_error(::CRYPTO_ERROR_NONE);
    respB.mutable_load_key()->set_key_id(22);
    transport->deliverResponse(respB, RPC_STATUS_OK, idB);
    ASSERT_TRUE(opB.isComplete());
    EXPECT_FALSE(opA.isComplete());

    ::CryptoResponse respA;
    respA.set_error(::CRYPTO_ERROR_NONE);
    respA.mutable_load_key()->set_key_id(11);
    transport->deliverResponse(respA, RPC_STATUS_OK, idA);
    ASSERT_TRUE(opA.isComplete());

    uint8_t buf[64];
    size_t size = sizeof(buf);
    ASSERT_TRUE(opA.get(buf, &size, 1000));
    ::LoadKeyResponse payloadA;
    ASSERT_TRUE(payloadA.ParseFromArray(buf, static_cast<int>(size)));
    EXPECT_EQ(payloadA.key_id(), 11u);
    size = sizeof(buf);
    ASSERT_TRUE(opB.get(buf, &size, 1000));
    ::LoadKeyResponse payloadB;
    ASSERT_TRUE(payloadB.ParseFromArray(buf, static_cast<int>(size)));
    EXPECT_EQ(payloadB.key_id(), 22u);
}

TEST(CryptoClient, StaleTaggedResponseIsDropped) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});

    // A tagged id that matches no pending operation must not complete it.
    ::CryptoResponse stale;
    stale.set_error(::CRYPTO_ERROR_NONE);
    stale.mutable_load_key()->set_key_id(99);
    transport->deliverResponse(stale, RPC_STATUS_OK, (1ULL << 63) | 0xDEAD);
    EXPECT_FALSE(op.isComplete());

    ::CryptoResponse real;
    real.set_error(::CRYPTO_ERROR_NONE);
    real.mutable_load_key()->set_key_id(5);
    transport->deliverResponse(real);  // untagged -> FIFO fallback
    ASSERT_TRUE(op.isComplete());
    uint8_t buf[64];
    size_t size = sizeof(buf);
    ASSERT_TRUE(op.get(buf, &size, 1000));
    ::LoadKeyResponse payload;
    ASSERT_TRUE(payload.ParseFromArray(buf, static_cast<int>(size)));
    EXPECT_EQ(payload.key_id(), 5u);
}

TEST(CryptoClient, TeardownDuringInFlightDispatchFailsOperation) {
    auto transport = std::make_shared<GatedTransport>();
    std::shared_ptr<fc::IFireboltCrypto> crypto;
    std::optional<fc::LoadKeyOperation> op;
    std::thread t;

    {
        fc::CryptoClient client(transport);
        crypto = client.getCryptoInterfaceV1();

        // Dispatch blocks inside the gated send() while holding the queue
        // entry; destroying the client must fail the operation even though
        // its send has not returned yet.
        t = std::thread([&] {
            op = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});
        });
        while (transport->sentRequests().empty()) std::this_thread::yield();
        // Client is destroyed at scope exit while t is still inside send().
    }

    // The send is still gated; release it so dispatch can return. The op
    // handle only materializes now, already failed by teardown.
    transport->releaseSend();
    t.join();
    ASSERT_TRUE(op.has_value());

    ASSERT_TRUE(op->isComplete());
    ASSERT_TRUE(op->getError().has_value());
    EXPECT_EQ(*op->getError(), fc::CryptoError::OPERATION_FAILED);

    // A late response for the dead request must not resurrect it.
    ::CryptoResponse late;
    late.set_error(::CRYPTO_ERROR_NONE);
    late.mutable_load_key()->set_key_id(1);
    transport->deliverResponse(late);
    EXPECT_EQ(*op->getError(), fc::CryptoError::OPERATION_FAILED);
}

TEST(CryptoClient, FailedLocalMappingReleasesGatewayBuffer) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->allocateSharedBuffer(4096);

    // The gateway reports success but the shm name does not exist locally,
    // so the buffer can be neither opened nor mapped.
    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_NONE);
    auto* alloc = response.mutable_allocate_shared_buffer();
    alloc->set_buffer_id("buf-orphaned-1");
    alloc->set_name("/firebolt-test-missing-shm");
    alloc->set_size(4096);
    transport->deliverResponse(response);

    ASSERT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::OPERATION_FAILED);

    // A best-effort release for the orphaned gateway allocation follows on a
    // deferred thread (the receive callback must not call transport->send()).
    std::vector<std::vector<uint8_t>> sent;
    for (int i = 0; i < 2000 && sent.size() < 2u; ++i) {
        sent = transport->sentRequests();
        if (sent.size() < 2u) std::this_thread::yield();
    }
    ASSERT_EQ(sent.size(), 2u);
    RpcRequest envelope;
    ASSERT_TRUE(envelope.ParseFromArray(sent[1].data(), static_cast<int>(sent[1].size())));
    ::CryptoRequest proto;
    ASSERT_TRUE(proto.ParseFromString(envelope.payload()));
    EXPECT_EQ(proto.operation(), ::CRYPTO_OPERATION_RELEASE_SHARED_BUFFER);
    EXPECT_EQ(proto.release_shared_buffer().buffer_id(), "buf-orphaned-1");
}

TEST(CryptoClient, InterfaceOperationsFailAfterClientDestruction) {
    auto transport = std::make_shared<MockBufferTransport>();
    std::shared_ptr<fc::IFireboltCrypto> crypto;
    {
        fc::CryptoClient client(transport);
        crypto = client.getCryptoInterfaceV1();
    }

    // The interface object is still alive but the client is gone: operations
    // must fail cleanly rather than crash or use freed state.
    auto op = crypto->loadKey(fc::LoadKeyRequest{"key", std::nullopt});
    EXPECT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::OPERATION_FAILED);
}

} // namespace
