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

#include <memory>

namespace fc = firebolt::crypto;

namespace {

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

    ::CryptoRequest proto;
    ASSERT_TRUE(proto.ParseFromArray(sent[0].data(), static_cast<int>(sent[0].size())));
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
    std::string serialized;
    response.SerializeToString(&serialized);
    transport->deliver(std::vector<uint8_t>(serialized.begin(), serialized.end()));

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
    std::string serialized;
    response.SerializeToString(&serialized);
    transport->deliver(std::vector<uint8_t>(serialized.begin(), serialized.end()));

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
    std::string serialized;
    response.SerializeToString(&serialized);
    transport->deliver(std::vector<uint8_t>(serialized.begin(), serialized.end()));

    EXPECT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), fc::CryptoError::INVALID_KEY_NAME);
    EXPECT_TRUE(errorCalled);
    EXPECT_EQ(error, fc::CryptoError::INVALID_KEY_NAME);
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
