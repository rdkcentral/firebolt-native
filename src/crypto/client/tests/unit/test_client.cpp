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

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <optional>
#include <stdexcept>
#include <thread>

namespace fc = firebolt::crypto;

namespace {

// Transport whose send() blocks until the test releases it, modelling the
// synchronous request/response behaviour of SecureTransport.
class GatedTransport : public MockBufferTransport {
public:
    bool send(const std::vector<uint8_t>& data) override {
        if (!MockBufferTransport::send(data)) return false;
        // Optional hook runs on the sender thread inside send(), modelling
        // transports like SecureTransport that deliver responses inline.
        std::function<void()> hook;
        {
            std::lock_guard<std::mutex> lock(m_gateMutex);
            hook = std::move(m_sendHook);
            m_sendHook = nullptr;
        }
        if (hook) hook();
        std::unique_lock<std::mutex> lock(m_gateMutex);
        m_gateCv.wait(lock, [this] { return m_permits > 0; });
        --m_permits;
        ++m_completed;
        return true;
    }

    // Installs a one-shot hook invoked inside the next send() call.
    void setSendHook(std::function<void()> hook) {
        std::lock_guard<std::mutex> lock(m_gateMutex);
        m_sendHook = std::move(hook);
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
    std::function<void()> m_sendHook;
    int m_permits = 0;
    size_t m_completed = 0;
};

// Transport whose send() delivers the response synchronously inside the
// call, modelling SecureTransport's inline request/response. The first send
// waits on a gate so the test can register callbacks while in flight; the
// gate stays open afterwards so follow-up sends complete immediately.
class SyncRespondTransport : public MockBufferTransport {
public:
    bool send(const std::vector<uint8_t>& data) override {
        if (!MockBufferTransport::send(data)) return false;
        {
            std::unique_lock<std::mutex> lock(m_gateMutex);
            m_gateCv.wait(lock, [this] { return m_open; });
        }
        ::CryptoResponse response;
        response.set_error(::CRYPTO_ERROR_NONE);
        response.mutable_load_key()->set_key_id(42);
        deliverResponse(response);
        return true;
    }

    void openGate() {
        {
            std::lock_guard<std::mutex> lock(m_gateMutex);
            m_open = true;
        }
        m_gateCv.notify_all();
    }

private:
    std::mutex m_gateMutex;
    std::condition_variable m_gateCv;
    bool m_open = false;
};

// Transport whose next send() throws, modelling a transport that raises
// instead of returning false.
class ThrowingSendTransport : public MockBufferTransport {
public:
    bool send(const std::vector<uint8_t>& data) override {
        if (m_throwOnce.exchange(false)) {
            throw std::runtime_error("send failed");
        }
        return MockBufferTransport::send(data);
    }

    void armThrow() { m_throwOnce.store(true); }

private:
    std::atomic<bool> m_throwOnce {false};
};

// Sends run on the client's dispatcher thread, so tests must wait for them
// rather than assuming they completed before the operation call returned.
template <typename Pred>
void waitFor(Pred&& pred, std::chrono::milliseconds timeout = std::chrono::seconds(5)) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (!pred() && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
    }
}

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

    // The send runs on the dispatcher thread.
    waitFor([&] { return transport->sentRequests().size() >= 1u; });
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

    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});

    bool called = false;
    uint32_t keyId = 0;
    op.Then([&](const fc::LoadKeyResult& result) {
        keyId = result.keyId;
        called = true;
    });

    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_NONE);
    response.mutable_load_key()->set_key_id(55);
    transport->deliverResponse(response);

    // Callbacks run on the client's callback dispatcher, not inline.
    waitFor([&] { return called; });
    EXPECT_TRUE(called);
    EXPECT_EQ(keyId, 55u);
}

TEST(CryptoClient, ErrorResponseSurfacesCryptoError) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "missing-key", std::nullopt});

    bool errorCalled = false;
    fc::CryptoError error = fc::CryptoError::NONE;
    op.OnError([&](fc::CryptoError e) {
        error = e;
        errorCalled = true;
    });

    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_INVALID_KEY_NAME);
    response.mutable_load_key();
    transport->deliverResponse(response);

    EXPECT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::INVALID_KEY_NAME);
    waitFor([&] { return errorCalled; });
    EXPECT_TRUE(errorCalled);
    EXPECT_EQ(error, fc::CryptoError::INVALID_KEY_NAME);
}

TEST(CryptoClient, FailedOperationReleasesSuccessCallbacks) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});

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

TEST(CryptoClient, CallbacksRegisteredAfterCompletionAreNotRetained) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});

    ::CryptoResponse response;
    response.mutable_load_key()->set_key_id(7);
    transport->deliverResponse(response);
    ASSERT_TRUE(op.isComplete());
    ASSERT_FALSE(op.getError().has_value());

    // Late registrations fire/discard locally; if either stayed stored its
    // self-capture would keep the operation (and the probe) alive forever.
    auto thenProbe = std::make_shared<int>(1);
    auto errorProbe = std::make_shared<int>(2);
    std::weak_ptr<int> weakThenProbe = thenProbe;
    std::weak_ptr<int> weakErrorProbe = errorProbe;

    bool thenCalled = false;
    op.Then([op, thenProbe, &thenCalled](const fc::LoadKeyResult& r) {
        thenCalled = true;
        EXPECT_EQ(r.keyId, 7);
    });
    op.OnError([op, errorProbe](fc::CryptoError) {});
    thenProbe.reset();
    errorProbe.reset();

    EXPECT_TRUE(thenCalled);

    op = fc::LoadKeyOperation();
    EXPECT_TRUE(weakThenProbe.expired());
    EXPECT_TRUE(weakErrorProbe.expired());
}

TEST(CryptoClient, RpcEnvelopeErrorStatusMapsToCryptoError) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});
    transport->deliverResponse(::CryptoResponse{}, RPC_STATUS_INTERNAL);

    ASSERT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::OPERATION_FAILED);

    auto op2 = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});
    transport->deliverResponse(::CryptoResponse{}, RPC_STATUS_MALFORMED_REQUEST);

    ASSERT_TRUE(op2.isComplete());
    ASSERT_TRUE(op2.getError().has_value());
    EXPECT_EQ(*op2.getError(), fc::CryptoError::INVALID_PARAMETERS);
}

TEST(CryptoClient, NonCryptoServiceResponseIsIgnored) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});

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

    // t1 dispatches first; the single sender thread performs its gated send,
    // so t2's request can only be sent after t1's send returns.
    std::thread t1([&] {
        opA = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-a", std::nullopt});
    });
    waitFor([&] { return !transport->sentRequests().empty(); });

    std::thread t2([&] {
        opB = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-b", std::nullopt});
    });

    // Give t2 every chance to (incorrectly) be sent while t1 is blocked.
    // The single sender keeps it queued behind t1's in-flight send.
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(transport->sentRequests().size(), 1u);

    transport->releaseSend();
    waitFor([&] { return transport->sentRequests().size() >= 2u; });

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

TEST(CryptoClient, ThenCallbackCanDispatchAnotherOperation) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto opA = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-a", std::nullopt});

    fc::LoadKeyOperation opB;
    bool thenBCalled = false;
    opA.Then([&](const fc::LoadKeyResult&) {
        // This callback runs on the client's callback dispatcher thread;
        // issuing another operation must queue the request, not call
        // send() inline.
        opB = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-b", std::nullopt});
        opB.Then([&](const fc::LoadKeyResult&) { thenBCalled = true; });
    });

    ::CryptoResponse respA;
    respA.set_error(::CRYPTO_ERROR_NONE);
    respA.mutable_load_key()->set_key_id(11);
    transport->deliverResponse(respA);

    ASSERT_TRUE(opA.isComplete());
    EXPECT_FALSE(opB.isComplete());

    // The re-entrant request was queued and sent by the dispatcher thread.
    waitFor([&] { return transport->sentRequests().size() >= 2u; });

    ::CryptoResponse respB;
    respB.set_error(::CRYPTO_ERROR_NONE);
    respB.mutable_load_key()->set_key_id(22);
    transport->deliverResponse(respB);

    waitFor([&] { return thenBCalled; });
    EXPECT_TRUE(thenBCalled);
    EXPECT_FALSE(opB.getError().has_value());
}

TEST(CryptoClient, BlockingFollowUpGetInsideThenDoesNotStallSender) {
    auto transport = std::make_shared<SyncRespondTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto opA = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-a", std::nullopt});

    // The sender thread is blocked inside A's gated send(); registering the
    // callback now guarantees it is stored, not fired via the late path.
    bool followUpDone = false;
    opA.Then([&](const fc::LoadKeyResult&) {
        // Blocks until the follow-up completes. If callbacks ran inline on
        // the completing thread this would be the sole sender thread, the
        // follow-up could never be transmitted, and get() would time out.
        auto opB = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-b", std::nullopt});
        uint8_t buffer[64];
        size_t size = sizeof(buffer);
        followUpDone = opB.get(buffer, &size, 2000);
    });

    transport->openGate();
    waitFor([&] { return followUpDone; });
    EXPECT_TRUE(followUpDone);
}

TEST(CryptoClient, ThrowingSendFailsOperationAndSenderSurvives) {
    auto transport = std::make_shared<ThrowingSendTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    transport->armThrow();
    auto opA = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-a", std::nullopt});

    // The throw is contained: the op fails and the sender thread lives on.
    waitFor([&] { return opA.isComplete(); });
    ASSERT_TRUE(opA.isComplete());
    ASSERT_TRUE(opA.getError().has_value());
    EXPECT_EQ(*opA.getError(), fc::CryptoError::OPERATION_FAILED);

    auto opB = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-b", std::nullopt});
    waitFor([&] { return transport->sentRequests().size() >= 1u; });
    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_NONE);
    response.mutable_load_key()->set_key_id(5);
    transport->deliverResponse(response);

    ASSERT_TRUE(opB.isComplete());
    EXPECT_FALSE(opB.getError().has_value());
}

TEST(CryptoClient, ThrowingThenCallbackDoesNotKillCallbackDispatcher) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto opA = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-a", std::nullopt});
    opA.Then([](const fc::LoadKeyResult&) { throw std::runtime_error("boom"); });

    ::CryptoResponse respA;
    respA.set_error(::CRYPTO_ERROR_NONE);
    respA.mutable_load_key()->set_key_id(1);
    transport->deliverResponse(respA);
    ASSERT_TRUE(opA.isComplete());

    // The throwing task ran (and was contained) on the dispatcher thread;
    // a later operation's callback must still be invoked.
    auto opB = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-b", std::nullopt});
    bool bCalled = false;
    opB.Then([&](const fc::LoadKeyResult&) { bCalled = true; });

    ::CryptoResponse respB;
    respB.set_error(::CRYPTO_ERROR_NONE);
    respB.mutable_load_key()->set_key_id(2);
    transport->deliverResponse(respB);

    waitFor([&] { return bCalled; });
    EXPECT_TRUE(bCalled);
    EXPECT_FALSE(opB.getError().has_value());
}

TEST(CryptoClient, MismatchedSuccessPayloadFailsOperation) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    // Pending op is loadKey; a successful generate_random payload must not
    // complete it with a default LoadKeyResult.
    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});

    ::CryptoResponse wrong;
    wrong.set_error(::CRYPTO_ERROR_NONE);
    wrong.mutable_generate_random()->set_random_value("abc");
    transport->deliverResponse(wrong);

    ASSERT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::OPERATION_FAILED);

    // Same for a success response with no payload at all.
    auto op2 = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});
    transport->deliverResponse(::CryptoResponse{});

    ASSERT_TRUE(op2.isComplete());
    ASSERT_TRUE(op2.getError().has_value());
    EXPECT_EQ(*op2.getError(), fc::CryptoError::OPERATION_FAILED);
}

TEST(CryptoClient, RawThenRegisteredAfterSuccessFiresImmediately) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});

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

    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "missing", std::nullopt});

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

TEST(CryptoClient, OnErrorFiresWhenSendFails) {
    auto transport = std::make_shared<MockBufferTransport>();
    transport->setConnected(false);
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    // The send runs on the dispatcher thread; the operation fails
    // asynchronously once the transport rejects it. The state is heap-held
    // so the callback stays valid even if the wait below times out.
    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});

    struct CallbackState {
        std::mutex mutex;
        std::condition_variable cv;
        bool called = false;
        fc::CryptoError error = fc::CryptoError::NONE;
    };
    auto state = std::make_shared<CallbackState>();
    op.OnError([state](fc::CryptoError e) {
        {
            std::lock_guard<std::mutex> lock(state->mutex);
            state->error = e;
            state->called = true;
        }
        state->cv.notify_one();
    });

    // isComplete() is set before the error callback runs, so wait for the
    // callback itself.
    {
        std::unique_lock<std::mutex> lock(state->mutex);
        state->cv.wait_for(lock, std::chrono::seconds(5),
                           [&] { return state->called; });
    }
    ASSERT_TRUE(op.isComplete());
    EXPECT_TRUE(state->called);
    EXPECT_EQ(state->error, fc::CryptoError::OPERATION_FAILED);
}

TEST(CryptoClient, PendingOpsFailWhenClientDestroyed) {
    auto transport = std::make_shared<MockBufferTransport>();
    std::shared_ptr<fc::IFireboltCrypto> crypto;
    fc::LoadKeyOperation op;
    {
        fc::CryptoClient client(transport);
        crypto = client.getCryptoInterfaceV1();
        op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});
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

    auto opA = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-a", std::nullopt});
    auto opB = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-b", std::nullopt});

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

TEST(CryptoClient, SmallerRequestLayoutIsRejectedBeforeAdapting) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    // A caller built against an older, smaller struct layout advertises a
    // size below this build's sizeof(); the operation must fail without the
    // adapter reading members past the caller's object (ABI rule CPP13).
    fc::LoadKeyRequest request;
    request.size = 0;
    request.keyName = "key";
    auto op = crypto->loadKey(request);

    ASSERT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::INVALID_PARAMETERS);
    EXPECT_TRUE(transport->sentRequests().empty());
}

TEST(CryptoClient, TaggedRequestIdsCorrelateOutOfOrderResponses) {
    auto transport = std::make_shared<MockBufferTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    auto opA = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-a", std::nullopt});
    auto opB = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-b", std::nullopt});

    // Recover the tagged request ids the client put on the wire.
    waitFor([&] { return transport->sentRequests().size() >= 2u; });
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

    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});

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

TEST(CryptoClient, StaleReplyForCanceledSendDoesNotConsumeNextOperation) {
    auto transport = std::make_shared<GatedTransport>();
    fc::CryptoClient client(transport);
    auto crypto = client.getCryptoInterfaceV1();

    // The hook runs on the sender thread inside send() for A's request,
    // modelling SecureTransport delivering the reply inline. It waits until
    // the test has drained A, then delivers A's untagged reply.
    std::atomic<bool> fireHook {false};
    std::atomic<bool> hookDelivered {false};
    transport->setSendHook([&] {
        while (!fireHook.load(std::memory_order_acquire)) std::this_thread::yield();
        ::CryptoResponse stale;
        stale.set_error(::CRYPTO_ERROR_NONE);
        stale.mutable_load_key()->set_key_id(11);
        transport->deliverResponse(stale);
        hookDelivered.store(true, std::memory_order_release);
    });

    auto opA = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-a", std::nullopt});

    // The dispatcher thread is now inside the gated send() for A, spinning
    // in the hook.
    waitFor([&] { return transport->sentRequests().size() >= 1u; });

    fc::LoadKeyOperation opB;
    std::atomic<bool> opBDispatched {false};
    opA.OnError([&](fc::CryptoError) {
        // Queued from A's failure callback while A's send is still in
        // flight. Callbacks run on the callback dispatcher thread.
        opB = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key-b", std::nullopt});
        opBDispatched.store(true, std::memory_order_release);
    });

    // Disconnect drains A; B is enqueued but has not been sent.
    transport->setConnected(false);
    ASSERT_TRUE(opA.isComplete());
    ASSERT_TRUE(opA.getError().has_value());
    EXPECT_EQ(*opA.getError(), fc::CryptoError::OPERATION_FAILED);

    // Deliver A's stale untagged reply inside its still-blocked send().
    fireHook.store(true, std::memory_order_release);
    waitFor([&] { return hookDelivered.load(std::memory_order_acquire); });
    waitFor([&] { return opBDispatched.load(std::memory_order_acquire); });

    // The stale reply must be discarded, not consumed by B's pending slot.
    EXPECT_FALSE(opB.isComplete());

    // Releasing the gate lets the sender finish A's send and attempt B's,
    // which fails because the transport is disconnected.
    transport->releaseSend();
    waitFor([&] { return opB.isComplete(); });
    ASSERT_TRUE(opB.getError().has_value());
    EXPECT_EQ(*opB.getError(), fc::CryptoError::OPERATION_FAILED);
}

TEST(CryptoClient, TeardownDuringInFlightDispatchFailsOperation) {
    auto transport = std::make_shared<GatedTransport>();
    fc::LoadKeyOperation op;

    {
        fc::CryptoClient client(transport);
        auto crypto = client.getCryptoInterfaceV1();

        // The dispatcher thread picks up the request and blocks inside the
        // gated send(); destroying the client must fail the operation even
        // though its send has not returned yet.
        op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});
        waitFor([&] { return !transport->sentRequests().empty(); });
        // Client is destroyed at scope exit while the sender is inside send().
    }

    // The send is still gated; release it so the sender thread can finish.
    // The op was already failed by teardown.
    transport->releaseSend();

    ASSERT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::OPERATION_FAILED);

    // A late response for the dead request must not resurrect it.
    ::CryptoResponse late;
    late.set_error(::CRYPTO_ERROR_NONE);
    late.mutable_load_key()->set_key_id(1);
    transport->deliverResponse(late);
    EXPECT_EQ(*op.getError(), fc::CryptoError::OPERATION_FAILED);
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

    // A best-effort release for the orphaned gateway allocation follows on
    // the sender thread (dispatch() only enqueues).
    waitFor([&] { return transport->sentRequests().size() >= 2u; });
    auto sent = transport->sentRequests();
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
    auto op = crypto->loadKey(fc::LoadKeyRequest{sizeof(fc::LoadKeyRequest), "key", std::nullopt});
    EXPECT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::OPERATION_FAILED);
}

} // namespace
