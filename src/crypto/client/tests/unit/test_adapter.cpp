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

#include "Adapter.h"

namespace fc = firebolt::crypto;

namespace {

TEST(Adapter, LoadKeyRequestToProto) {
    fc::LoadKeyRequest request;
    request.keyName = "key-locator-123";
    request.provisionType = fc::ProvisionType::PRE_PROVISIONED_GLOBAL;

    ::CryptoRequest proto = fc::adapter::toProto(request);

    EXPECT_EQ(proto.operation(), ::CRYPTO_OPERATION_LOAD_KEY);
    EXPECT_EQ(proto.load_key().locator(), "key-locator-123");
    EXPECT_EQ(proto.load_key().provision_type(), ::PROVISION_TYPE_PRE_PROVISIONED_GLOBAL);
}

TEST(Adapter, LoadKeyResponseFromProto) {
    ::LoadKeyResponse response;
    response.set_key_id(42);

    fc::LoadKeyResult result = fc::adapter::fromProto(response);
    EXPECT_EQ(result.keyId, 42u);
}

TEST(Adapter, GenerateKeyRequestToProto) {
    fc::GenerateKeyRequest request;
    request.keyParam = fc::GenerateKeyAlgorithm::AES256;
    request.keyUsage = std::vector<fc::KeyUsage>{fc::KeyUsage::ENCRYPT, fc::KeyUsage::DECRYPT};

    ::CryptoRequest proto = fc::adapter::toProto(request);

    EXPECT_EQ(proto.operation(), ::CRYPTO_OPERATION_GENERATE_KEY);
    EXPECT_EQ(proto.generate_key().algorithm(), ::GENERATE_KEY_ALGORITHM_AES256);
    ASSERT_EQ(proto.generate_key().key_usage_size(), 2);
    EXPECT_EQ(proto.generate_key().key_usage(0), ::KEY_USAGE_ENCRYPT);
    EXPECT_EQ(proto.generate_key().key_usage(1), ::KEY_USAGE_DECRYPT);
}

TEST(Adapter, DeriveSessionKeysMapsPeerPublicKeyId) {
    fc::DeriveSessionKeysRequest request;
    request.algorithm = fc::KeyPairAlgorithm::AUTH_DH;
    request.privateKeyId = 1;
    request.peerPublicKeyId = 2;
    request.derivationKeyId = 3;

    ::CryptoRequest proto = fc::adapter::toProto(request);
    const auto& payload = proto.derive_session_keys();

    EXPECT_EQ(payload.algorithm(), ::KEY_PAIR_ALGORITHM_AUTH_DH);
    EXPECT_EQ(payload.private_key_id(), 1u);
    EXPECT_EQ(payload.public_key_id(), 2u);   // peerPublicKeyId -> public_key_id
    EXPECT_EQ(payload.derivation_key_id(), 3u);
}

TEST(Adapter, SignRequestToProtoUsesBufferIdAndRegions) {
    fc::SharedBuffer buffer("buf-1", "/nonexistent-shm", 1024);
    fc::SignRequest request;
    request.buffer = buffer;
    request.algorithm = fc::SignatureAlgorithm::HMAC;
    request.keyId = 7;
    request.digestAlgorithm = fc::DigestAlgorithm::SHA256;
    request.inputDataOffset = 16;
    request.inputDataLength = 100;

    ::CryptoRequest proto = fc::adapter::toProto(request);
    const auto& payload = proto.sign();

    EXPECT_EQ(proto.operation(), ::CRYPTO_OPERATION_SIGN);
    EXPECT_EQ(payload.buffer_id(), "buf-1");
    EXPECT_EQ(payload.algorithm(), ::SIGN_ALGORITHM_HMAC);
    EXPECT_EQ(payload.key_id(), 7u);
    EXPECT_EQ(payload.digest_algorithm(), ::DIGEST_ALGORITHM_SHA256);
    EXPECT_EQ(payload.input_data().offset(), 16u);
    EXPECT_EQ(payload.input_data().length(), 100u);
}

TEST(Adapter, EncryptRequestOmitsInitDataWhenUnset) {
    fc::SharedBuffer buffer("buf-2", "/nonexistent-shm", 2048);
    fc::EncryptRequest request;
    request.buffer = buffer;
    request.cipherAlgorithm = fc::CipherAlgorithm::AES_CBC;
    request.keyId = 3;
    request.inputDataOffset = 0;
    request.inputDataLength = 512;

    ::CryptoRequest proto = fc::adapter::toProto(request);

    EXPECT_FALSE(proto.encrypt().has_init_data());
    EXPECT_EQ(proto.encrypt().input_data().offset(), 0u);
    EXPECT_EQ(proto.encrypt().input_data().length(), 512u);
}

TEST(Adapter, GetKeyInfoResponseFromProto) {
    ::GetKeyInfoResponse response;
    response.set_key_type(::KEY_TYPE_SYMMETRIC);
    response.set_key_algorithm(::KEY_ALGORITHM_AES_CBC);
    response.add_key_usage(::KEY_USAGE_ENCRYPT);
    response.add_key_usage(::KEY_USAGE_DECRYPT);

    fc::GetKeyInfoResult result = fc::adapter::fromProto(response);

    EXPECT_EQ(result.keyType, fc::KeyType::SYMMETRIC);
    EXPECT_EQ(result.keyAlgorithm, fc::KeyAlgorithm::AES_CBC);
    ASSERT_EQ(result.keyUsage.size(), 2u);
    EXPECT_EQ(result.keyUsage[0], fc::KeyUsage::ENCRYPT);
    EXPECT_EQ(result.keyUsage[1], fc::KeyUsage::DECRYPT);
}

TEST(Adapter, VerifyResponseFromProto) {
    ::VerifyResponse response;
    response.set_verification_status(true);
    EXPECT_TRUE(fc::adapter::fromProto(response));

    response.set_verification_status(false);
    EXPECT_FALSE(fc::adapter::fromProto(response));
}

TEST(Adapter, ErrorConversionsAreIdentity) {
    for (int32_t value = 0; value <= 13; ++value) {
        auto protoError = static_cast<::CryptoError>(value);
        EXPECT_EQ(static_cast<int32_t>(fc::adapter::fromProto(protoError)), value);
        EXPECT_EQ(static_cast<int32_t>(fc::adapter::toProto(
            static_cast<fc::CryptoError>(value))), value);
    }
}

TEST(Adapter, ResponsePayloadBytesReturnsSerializedPayload) {
    ::CryptoResponse response;
    response.set_error(::CRYPTO_ERROR_NONE);
    response.mutable_load_key()->set_key_id(99);

    auto bytes = fc::adapter::responsePayloadBytes(response);
    ASSERT_FALSE(bytes.empty());

    ::LoadKeyResponse payload;
    ASSERT_TRUE(payload.ParseFromArray(bytes.data(), static_cast<int>(bytes.size())));
    EXPECT_EQ(payload.key_id(), 99u);
}

TEST(Adapter, ExportKeyResponseFromProto) {
    ::ExportKeyResponse response;
    response.set_key_blob(std::string("\x01\x02\x03\x04", 4));

    fc::ExportKeyResult result = fc::adapter::fromProto(response);
    ASSERT_EQ(result.keyBlob.size(), 4u);
    EXPECT_EQ(result.keyBlob[0], 0x01);
    EXPECT_EQ(result.keyBlob[3], 0x04);
}

TEST(Adapter, ImportKeyRequestToProto) {
    fc::ImportKeyRequest request;
    request.keyType = fc::KeyType::SYMMETRIC;
    request.importExportType = fc::ImportExportType::PROTECTED;
    request.keyBlob = {0xDE, 0xAD, 0xBE, 0xEF};

    ::CryptoRequest proto = fc::adapter::toProto(request);
    const auto& payload = proto.import_key();

    EXPECT_EQ(payload.key_type(), ::KEY_TYPE_SYMMETRIC);
    EXPECT_EQ(payload.import_export_type(), ::IMPORT_EXPORT_TYPE_PROTECTED);
    EXPECT_EQ(payload.key_blob().size(), 4u);
}

TEST(Adapter, AllocateSharedBufferResponseFromProto) {
    ::AllocateSharedBufferResponse response;
    response.set_buffer_id("buffer-123");
    response.set_name("/fb_test_shm_nonexistent");
    response.set_size(1024);

    // The SharedBuffer will fail to open (no such shm segment) but the ids
    // must still round-trip through the result object.
    fc::AllocateSharedBufferResult result = fc::adapter::fromProto(response);
    EXPECT_EQ(result.buffer.bufferId(), "buffer-123");
    EXPECT_EQ(result.buffer.name(), "/fb_test_shm_nonexistent");
}

} // namespace
