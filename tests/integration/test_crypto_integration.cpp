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

// Integration test: CryptoClient + mock buffer transport.
// Exercises every v1 operation, the async operation pattern, the shared
// buffer workflow, error propagation, and interface lifetime.

#include <gtest/gtest.h>

#include "firebolt/IFireboltBufferTransport.h"
#include "firebolt/crypto/CryptoClient.h"
#include "firebolt/crypto/IFireboltCrypto.h"

#include "crypto.pb.h"
#include "rpc.pb.h"
#include "ProtocolVersion.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstring>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

class MockTransport : public firebolt::IFireboltBufferTransport {
public:
    bool open() override { return true; }
    bool isConnected() override { return true; }
    void disconnect() override {}

    void onConnectionStatusChanged(
        std::function<void(bool, const std::string&)> callback) override {
        m_connectionCallback = std::move(callback);
    }

    bool send(const std::vector<uint8_t>& data) override {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_sent.push_back(data);
        return true;
    }

    void onMessageReceived(
        std::function<void(const std::vector<uint8_t>&)> callback) override {
        m_messageCallback = std::move(callback);
    }

    void deliver(::CryptoResponse* response) {
        // Responses arrive wrapped in the shared RpcResponse envelope.
        RpcResponse envelope;
        envelope.set_request_id(1);
        envelope.set_service(RPC_SERVICE_CRYPTO);
        envelope.set_schema_version(EYIL_RPC_SCHEMA_VERSION);
        envelope.set_status(RPC_STATUS_OK);
        envelope.set_payload(response->SerializeAsString());
        const std::string serialized = envelope.SerializeAsString();
        std::function<void(const std::vector<uint8_t>&)> callback;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            callback = m_messageCallback;
        }
        callback(std::vector<uint8_t>(serialized.begin(), serialized.end()));
    }

    void deliverError(::CryptoError error) {
        ::CryptoResponse response;
        response.set_error(error);
        deliver(&response);
    }

    size_t sentCount() {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_sent.size();
    }

private:
    std::mutex m_mutex;
    std::vector<std::vector<uint8_t>> m_sent;
    std::function<void(bool, const std::string&)> m_connectionCallback;
    std::function<void(const std::vector<uint8_t>&)> m_messageCallback;
};

class CryptoIntegration : public ::testing::Test {
protected:
    void SetUp() override {
        m_transport = std::make_shared<MockTransport>();
        m_client = std::make_unique<firebolt::crypto::CryptoClient>(m_transport);
        m_crypto = m_client->getCryptoInterfaceV1();
        ASSERT_NE(m_crypto, nullptr);
    }

    std::shared_ptr<MockTransport> m_transport;
    std::unique_ptr<firebolt::crypto::CryptoClient> m_client;
    std::shared_ptr<firebolt::crypto::IFireboltCrypto> m_crypto;
};

// Sends run on the client's dispatcher thread, so tests must wait for the
// expected number of sends rather than assuming they finished during the
// operation calls.
template <typename Pred>
void waitFor(Pred&& pred, std::chrono::milliseconds timeout = std::chrono::seconds(5)) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (!pred() && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
    }
}

// Sends the queued request count check helper.
size_t pendingSends(MockTransport& transport) { return transport.sentCount(); }

TEST_F(CryptoIntegration, AllOperationsAreCallable) {
    // Key management
    m_crypto->loadKey(firebolt::crypto::LoadKeyRequest{sizeof(firebolt::crypto::LoadKeyRequest), "locator-1", std::nullopt});
    m_crypto->keyExists({sizeof(firebolt::crypto::KeyExistsRequest), "locator-1"});
    m_crypto->unloadKey(1);
    m_crypto->flushKeys();

    // Key generation / derivation
    firebolt::crypto::GenerateKeyPairRequest gkp;
    gkp.algorithm = firebolt::crypto::KeyPairAlgorithm::AUTH_DH;
    m_crypto->generateKeyPair(gkp);
    firebolt::crypto::DeriveSessionKeysRequest dsk;
    dsk.algorithm = firebolt::crypto::KeyPairAlgorithm::AUTH_DH;
    dsk.privateKeyId = 1;
    dsk.peerPublicKeyId = 2;
    dsk.derivationKeyId = 3;
    m_crypto->deriveSessionKeys(dsk);
    firebolt::crypto::GenerateKeyRequest gk;
    gk.keyParam = firebolt::crypto::GenerateKeyAlgorithm::AES256;
    m_crypto->generateKey(gk);
    m_crypto->getKeyInfo(1);

    // Import/export
    firebolt::crypto::ImportKeyRequest ik;
    ik.keyType = firebolt::crypto::KeyType::SYMMETRIC;
    ik.keyBlob = {1, 2, 3};
    m_crypto->importKey(ik);
    m_crypto->exportKey({sizeof(firebolt::crypto::ExportKeyRequest), 1, firebolt::crypto::ImportExportType::PROTECTED});

    // Random
    m_crypto->generateRandom(32);

    // Shared buffer lifecycle
    m_crypto->allocateSharedBuffer(4096);
    m_crypto->releaseSharedBuffer("buffer-1");

    // Buffer-based crypto ops need a SharedBuffer; use a detached one — the
    // request serializes buffer_id regardless of local mapping state.
    firebolt::crypto::SharedBuffer buf("buffer-1", "/nonexistent", 4096);
    firebolt::crypto::SignRequest signReq;
    signReq.buffer = buf;
    signReq.algorithm = firebolt::crypto::SignatureAlgorithm::HMAC;
    signReq.keyId = 1;
    signReq.digestAlgorithm = firebolt::crypto::DigestAlgorithm::SHA256;
    signReq.inputDataOffset = 0;
    signReq.inputDataLength = 16;
    m_crypto->sign(signReq);

    firebolt::crypto::VerifyRequest verifyReq;
    verifyReq.buffer = buf;
    verifyReq.algorithm = firebolt::crypto::SignatureAlgorithm::HMAC;
    verifyReq.keyId = 1;
    verifyReq.digestAlgorithm = firebolt::crypto::DigestAlgorithm::SHA256;
    verifyReq.inputDataOffset = 0;
    verifyReq.inputDataLength = 16;
    verifyReq.expectedSignatureOffset = 16;
    verifyReq.expectedSignatureLength = 32;
    m_crypto->verify(verifyReq);

    firebolt::crypto::EncryptRequest encReq;
    encReq.buffer = buf;
    encReq.cipherAlgorithm = firebolt::crypto::CipherAlgorithm::AES_CBC;
    encReq.keyId = 1;
    encReq.initDataOffset = 0;
    encReq.initDataLength = 16;
    encReq.inputDataOffset = 16;
    encReq.inputDataLength = 100;
    m_crypto->encrypt(encReq);

    firebolt::crypto::DecryptRequest decReq;
    decReq.buffer = buf;
    decReq.algorithm = firebolt::crypto::CipherAlgorithm::AES_CBC;
    decReq.keyId = 1;
    decReq.initDataOffset = 0;
    decReq.initDataLength = 16;
    decReq.encryptDataOffset = 16;
    decReq.encryptDataLength = 116;
    m_crypto->decrypt(decReq);

    // 17 operations were dispatched.
    waitFor([&] { return pendingSends(*m_transport) >= 17u; });
    EXPECT_EQ(pendingSends(*m_transport), 17u);
}

TEST_F(CryptoIntegration, AsyncThenOnErrorAndGetPatterns) {
    auto op = m_crypto->generateRandom(16);

    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_NONE);
    response.mutable_generate_random()->set_random_value(std::string(16, '\x5A'));

    std::atomic<bool> thenCalled {false};
    firebolt::crypto::GenerateRandomResult result;
    op.Then([&](const firebolt::crypto::GenerateRandomResult& r) {
        result = r;
        thenCalled.store(true, std::memory_order_release);
    });
    m_transport->deliver(&response);

    // Callbacks run on the client's callback dispatcher, not inline.
    waitFor([&] { return thenCalled.load(std::memory_order_acquire); });
    EXPECT_TRUE(thenCalled.load(std::memory_order_acquire));
    ASSERT_EQ(result.randomValue.size(), 16u);
    EXPECT_EQ(result.randomValue[0], 0x5A);
    EXPECT_TRUE(op.isComplete());
    EXPECT_FALSE(op.getError().has_value());

    // Sync get() returns the serialized payload.
    auto op2 = m_crypto->flushKeys();
    ::CryptoResponse empty;
    empty.set_error(::CRYPTO_ERROR_NONE);
    empty.mutable_flush_keys();
    m_transport->deliver(&empty);

    uint8_t buffer[8];
    size_t size = sizeof(buffer);
    EXPECT_TRUE(op2.get(buffer, &size, 1000));
    EXPECT_EQ(size, 0u);
}

TEST_F(CryptoIntegration, SharedBufferWorkflow) {
    // Simulate the gateway side: create a real POSIX shm segment and hand
    // its name to the client in the allocateSharedBuffer response.
    const std::string shmName = "/fb_crypto_itest_" + std::to_string(::getpid());
    int fd = ::shm_open(shmName.c_str(), O_CREAT | O_RDWR, 0600);
    ASSERT_GE(fd, 0);
    ASSERT_EQ(::ftruncate(fd, 4096), 0);

    auto allocOp = m_crypto->allocateSharedBuffer(4096);

    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_NONE);
    auto* payload = response.mutable_allocate_shared_buffer();
    payload->set_buffer_id("buffer-itest");
    payload->set_name(shmName);
    payload->set_size(4096);
    m_transport->deliver(&response);

    ASSERT_TRUE(allocOp.isComplete());
    ASSERT_FALSE(allocOp.getError().has_value());

    firebolt::crypto::SharedBuffer buffer;
    bool gotBuffer = false;
    allocOp.Then([&](const firebolt::crypto::AllocateSharedBufferResult& r) {
        buffer = r.buffer;
        gotBuffer = true;
    });
    EXPECT_TRUE(gotBuffer);
    EXPECT_TRUE(buffer.isOpen());
    EXPECT_EQ(buffer.bufferId(), "buffer-itest");
    EXPECT_EQ(buffer.name(), shmName);
    EXPECT_EQ(buffer.size(), 4096u);

    // Write input, "use" it in a crypto op request, read it back.
    std::memset(buffer.data(), 0x42, 4096);
    EXPECT_EQ(buffer.data()[100], 0x42);

    firebolt::crypto::SignRequest signReq;
    signReq.buffer = buffer;
    signReq.algorithm = firebolt::crypto::SignatureAlgorithm::HMAC;
    signReq.keyId = 1;
    signReq.digestAlgorithm = firebolt::crypto::DigestAlgorithm::SHA256;
    signReq.inputDataOffset = 0;
    signReq.inputDataLength = 64;
    auto signOp = m_crypto->sign(signReq);
    waitFor([&] { return pendingSends(*m_transport) >= 2u; });
    EXPECT_EQ(pendingSends(*m_transport), 2u);

    // Responses are matched FIFO: answer the sign op before releasing.
    ::CryptoResponse signResp;
    signResp.set_error(::CRYPTO_ERROR_NONE);
    signResp.mutable_sign()->mutable_signature()->set_offset(2048);
    signResp.mutable_sign()->mutable_signature()->set_length(32);
    m_transport->deliver(&signResp);
    ASSERT_TRUE(signOp.isComplete());

    // Release on the gateway, close locally.
    auto releaseOp = m_crypto->releaseSharedBuffer(buffer.bufferId());
    ::CryptoResponse releaseResp;
    releaseResp.set_error(::CRYPTO_ERROR_NONE);
    releaseResp.mutable_release_shared_buffer();
    m_transport->deliver(&releaseResp);
    EXPECT_TRUE(releaseOp.isComplete());
    EXPECT_FALSE(releaseOp.getError().has_value());

    buffer.close();
    EXPECT_FALSE(buffer.isOpen());

    ::close(fd);
    ::shm_unlink(shmName.c_str());
}

TEST_F(CryptoIntegration, ErrorHandlingPropagatesGatewayErrors) {
    auto op = m_crypto->sign(firebolt::crypto::SignRequest{sizeof(firebolt::crypto::SignRequest), });

    m_transport->deliverError(::CRYPTO_ERROR_BUFFER_OVERFLOW);

    ASSERT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), firebolt::crypto::CryptoError::BUFFER_OVERFLOW);
}

TEST_F(CryptoIntegration, InterfaceLifetimeAfterClientDestruction) {
    auto crypto = m_crypto;
    m_client.reset();

    auto op = crypto->generateRandom(8);
    ASSERT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), firebolt::crypto::CryptoError::OPERATION_FAILED);
}

} // namespace
