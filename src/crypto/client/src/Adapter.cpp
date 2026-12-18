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

#include "Adapter.h"

#include <google/protobuf/message.h>

namespace firebolt {
namespace crypto {
namespace adapter {

namespace {

// Enum conversions are static_casts: the public enums mirror the crypto.proto
// enumerators with identical numeric values.
template <typename ProtoEnum, typename ApiEnum>
ProtoEnum toProtoEnum(ApiEnum value) {
    return static_cast<ProtoEnum>(static_cast<int32_t>(value));
}

template <typename ApiEnum, typename ProtoEnum>
ApiEnum fromProtoEnum(ProtoEnum value) {
    return static_cast<ApiEnum>(static_cast<int32_t>(value));
}

void setRegion(::BufferRegion* region, const BufferRegion& api) {
    region->set_offset(api.offset);
    region->set_length(api.length);
}

std::vector<uint8_t> toBytes(const std::string& data) {
    return std::vector<uint8_t>(data.begin(), data.end());
}

} // namespace

// ---------------------------------------------------------------------------
// Requests
// ---------------------------------------------------------------------------

::CryptoRequest toProto(const LoadKeyRequest& request) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_LOAD_KEY);
    auto* payload = cryptoRequest.mutable_load_key();
    payload->set_locator(request.keyName);
    if (request.provisionType.has_value()) {
        payload->set_provision_type(
            toProtoEnum<::ProvisionType>(*request.provisionType));
    }
    return cryptoRequest;
}

::CryptoRequest toProto(const KeyExistsRequest& request) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_KEY_EXISTS);
    cryptoRequest.mutable_key_exists()->set_locator(request.keyName);
    return cryptoRequest;
}

::CryptoRequest toProtoUnloadKey(uint32_t keyId) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_UNLOAD_KEY);
    cryptoRequest.mutable_unload_key()->set_key_id(keyId);
    return cryptoRequest;
}

::CryptoRequest toProtoFlushKeys() {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_FLUSH_KEYS);
    cryptoRequest.mutable_flush_keys();
    return cryptoRequest;
}

::CryptoRequest toProto(const GenerateKeyPairRequest& request) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_GENERATE_KEY_PAIR);
    auto* payload = cryptoRequest.mutable_generate_key_pair();
    if (request.algorithm.has_value()) {
        payload->set_algorithm(
            toProtoEnum<::KeyPairAlgorithm>(*request.algorithm));
    }
    if (request.parameters.has_value() && request.parameters->authDh.has_value()) {
        auto* authDh = payload->mutable_auth_dh();
        const auto& params = *request.parameters->authDh;
        authDh->set_prime_p(std::string(
            reinterpret_cast<const char*>(params.primeP.data()),
            params.primeP.size()));
        authDh->set_generator_g(params.generatorG);
    }
    return cryptoRequest;
}

::CryptoRequest toProto(const DeriveSessionKeysRequest& request) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_DERIVE_SESSION_KEYS);
    auto* payload = cryptoRequest.mutable_derive_session_keys();
    payload->set_algorithm(
        toProtoEnum<::KeyPairAlgorithm>(request.algorithm));
    payload->set_private_key_id(request.privateKeyId);
    payload->set_public_key_id(request.peerPublicKeyId);
    payload->set_derivation_key_id(request.derivationKeyId);
    return cryptoRequest;
}

::CryptoRequest toProto(const GenerateKeyRequest& request) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_GENERATE_KEY);
    auto* payload = cryptoRequest.mutable_generate_key();
    payload->set_algorithm(
        toProtoEnum<::GenerateKeyAlgorithm>(request.keyParam));
    if (request.keyUsage.has_value()) {
        for (auto usage : *request.keyUsage) {
            payload->add_key_usage(toProtoEnum<::KeyUsage>(usage));
        }
    }
    return cryptoRequest;
}

::CryptoRequest toProtoGetKeyInfo(uint32_t keyId) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_GET_KEY_INFO);
    cryptoRequest.mutable_get_key_info()->set_key_id(keyId);
    return cryptoRequest;
}

::CryptoRequest toProto(const ImportKeyRequest& request) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_IMPORT_KEY);
    auto* payload = cryptoRequest.mutable_import_key();
    payload->set_key_type(toProtoEnum<::KeyType>(request.keyType));
    if (request.importExportType.has_value()) {
        payload->set_import_export_type(
            toProtoEnum<::ImportExportType>(*request.importExportType));
    }
    payload->set_key_blob(std::string(
        reinterpret_cast<const char*>(request.keyBlob.data()),
        request.keyBlob.size()));
    return cryptoRequest;
}

::CryptoRequest toProtoExportKey(const ExportKeyRequest& request) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_EXPORT_KEY);
    auto* payload = cryptoRequest.mutable_export_key();
    payload->set_key_id(request.keyId);
    if (request.importExportType.has_value()) {
        payload->set_import_export_type(
            toProtoEnum<::ImportExportType>(*request.importExportType));
    }
    return cryptoRequest;
}

::CryptoRequest toProtoGenerateRandom(uint32_t numOfBytes) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_GENERATE_RANDOM);
    cryptoRequest.mutable_generate_random()->set_number_of_bytes(numOfBytes);
    return cryptoRequest;
}

::CryptoRequest toProto(const SignRequest& request) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_SIGN);
    auto* payload = cryptoRequest.mutable_sign();
    payload->set_buffer_id(request.buffer.bufferId());
    payload->set_algorithm(
        toProtoEnum<::SignatureAlgorithm>(request.algorithm));
    payload->set_key_id(request.keyId);
    payload->set_digest_algorithm(
        toProtoEnum<::DigestAlgorithm>(request.digestAlgorithm));
    setRegion(payload->mutable_input_data(),
              BufferRegion{request.inputDataOffset, request.inputDataLength});
    return cryptoRequest;
}

::CryptoRequest toProto(const VerifyRequest& request) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_VERIFY);
    auto* payload = cryptoRequest.mutable_verify();
    payload->set_buffer_id(request.buffer.bufferId());
    payload->set_algorithm(
        toProtoEnum<::SignatureAlgorithm>(request.algorithm));
    payload->set_key_id(request.keyId);
    payload->set_digest_algorithm(
        toProtoEnum<::DigestAlgorithm>(request.digestAlgorithm));
    setRegion(payload->mutable_input_data(),
              BufferRegion{request.inputDataOffset, request.inputDataLength});
    setRegion(payload->mutable_expected_signature(),
              BufferRegion{request.expectedSignatureOffset,
                           request.expectedSignatureLength});
    return cryptoRequest;
}

::CryptoRequest toProto(const EncryptRequest& request) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_ENCRYPT);
    auto* payload = cryptoRequest.mutable_encrypt();
    payload->set_buffer_id(request.buffer.bufferId());
    payload->set_algorithm(
        toProtoEnum<::CipherAlgorithm>(request.cipherAlgorithm));
    payload->set_key_id(request.keyId);
    if (request.initDataOffset.has_value()) {
        setRegion(payload->mutable_init_data(),
                  BufferRegion{*request.initDataOffset,
                               request.initDataLength.value_or(0)});
    }
    setRegion(payload->mutable_input_data(),
              BufferRegion{request.inputDataOffset, request.inputDataLength});
    return cryptoRequest;
}

::CryptoRequest toProto(const DecryptRequest& request) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_DECRYPT);
    auto* payload = cryptoRequest.mutable_decrypt();
    payload->set_buffer_id(request.buffer.bufferId());
    payload->set_algorithm(
        toProtoEnum<::CipherAlgorithm>(request.algorithm));
    payload->set_key_id(request.keyId);
    setRegion(payload->mutable_init_data(),
              BufferRegion{request.initDataOffset, request.initDataLength});
    setRegion(payload->mutable_encrypted_data(),
              BufferRegion{request.encryptDataOffset, request.encryptDataLength});
    return cryptoRequest;
}

::CryptoRequest toProtoAllocateSharedBuffer(uint32_t requestedSize) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_ALLOCATE_SHARED_BUFFER);
    cryptoRequest.mutable_allocate_shared_buffer()->set_requested_size(requestedSize);
    return cryptoRequest;
}

::CryptoRequest toProtoReleaseSharedBuffer(const std::string& bufferId) {
    ::CryptoRequest cryptoRequest;
    cryptoRequest.set_operation(::CRYPTO_OPERATION_RELEASE_SHARED_BUFFER);
    cryptoRequest.mutable_release_shared_buffer()->set_buffer_id(bufferId);
    return cryptoRequest;
}

// ---------------------------------------------------------------------------
// Responses
// ---------------------------------------------------------------------------

LoadKeyResult fromProto(const ::LoadKeyResponse& response) {
    return LoadKeyResult{sizeof(LoadKeyResult), response.key_id()};
}

KeyExistsResult fromProto(const ::KeyExistsResponse& response) {
    return KeyExistsResult{sizeof(KeyExistsResult), response.exists(), response.key_id()};
}

GenerateKeyPairResult fromProto(const ::GenerateKeyPairResponse& response) {
    return GenerateKeyPairResult{sizeof(GenerateKeyPairResult), response.private_key_id(),
                                 response.public_key_id()};
}

DeriveSessionKeysResult fromProto(const ::DeriveSessionKeysResponse& response) {
    return DeriveSessionKeysResult{sizeof(DeriveSessionKeysResult), response.encryption_key_id(),
                                   response.hmac_key_id(),
                                   response.wrapping_key_id()};
}

GenerateKeyResult fromProto(const ::GenerateKeyResponse& response) {
    return GenerateKeyResult{sizeof(GenerateKeyResult), response.key_id()};
}

GetKeyInfoResult fromProto(const ::GetKeyInfoResponse& response) {
    GetKeyInfoResult result;
    result.keyType = fromProtoEnum<KeyType>(response.key_type());
    result.keyAlgorithm = fromProtoEnum<KeyAlgorithm>(response.key_algorithm());
    result.keyUsage.reserve(response.key_usage_size());
    for (auto usage : response.key_usage()) {
        result.keyUsage.push_back(fromProtoEnum<KeyUsage>(usage));
    }
    return result;
}

ImportKeyResult fromProto(const ::ImportKeyResponse& response) {
    return ImportKeyResult{sizeof(ImportKeyResult), response.key_id()};
}

ExportKeyResult fromProto(const ::ExportKeyResponse& response) {
    return ExportKeyResult{sizeof(ExportKeyResult), toBytes(response.key_blob())};
}

GenerateRandomResult fromProto(const ::GenerateRandomResponse& response) {
    return GenerateRandomResult{sizeof(GenerateRandomResult), toBytes(response.random_value())};
}

SignResult fromProto(const ::SignResponse& response) {
    return SignResult{sizeof(SignResult), response.signature().offset(),
                      response.signature().length()};
}

bool fromProto(const ::VerifyResponse& response) {
    return response.verification_status();
}

EncryptResult fromProto(const ::EncryptResponse& response) {
    return EncryptResult{sizeof(EncryptResult), response.encrypted_data().offset(),
                         response.encrypted_data().length()};
}

DecryptResult fromProto(const ::DecryptResponse& response) {
    return DecryptResult{sizeof(DecryptResult), response.output_data().offset(),
                         response.output_data().length()};
}

AllocateSharedBufferResult fromProto(const ::AllocateSharedBufferResponse& response) {
    return AllocateSharedBufferResult{sizeof(AllocateSharedBufferResult), 
        SharedBuffer(response.buffer_id(), response.name(), response.size())};
}

std::vector<uint8_t> responsePayloadBytes(const ::CryptoResponse& response) {
    const ::google::protobuf::Message* payload = nullptr;
    switch (response.payload_case()) {
        case ::CryptoResponse::kLoadKey: payload = &response.load_key(); break;
        case ::CryptoResponse::kKeyExists: payload = &response.key_exists(); break;
        case ::CryptoResponse::kFlushKeys: payload = &response.flush_keys(); break;
        case ::CryptoResponse::kSign: payload = &response.sign(); break;
        case ::CryptoResponse::kVerify: payload = &response.verify(); break;
        case ::CryptoResponse::kGenerateKeyPair: payload = &response.generate_key_pair(); break;
        case ::CryptoResponse::kDeriveSessionKeys: payload = &response.derive_session_keys(); break;
        case ::CryptoResponse::kGetKeyInfo: payload = &response.get_key_info(); break;
        case ::CryptoResponse::kGenerateKey: payload = &response.generate_key(); break;
        case ::CryptoResponse::kUnloadKey: payload = &response.unload_key(); break;
        case ::CryptoResponse::kImportKey: payload = &response.import_key(); break;
        case ::CryptoResponse::kExportKey: payload = &response.export_key(); break;
        case ::CryptoResponse::kGenerateRandom: payload = &response.generate_random(); break;
        case ::CryptoResponse::kEncrypt: payload = &response.encrypt(); break;
        case ::CryptoResponse::kDecrypt: payload = &response.decrypt(); break;
        case ::CryptoResponse::kAllocateSharedBuffer: payload = &response.allocate_shared_buffer(); break;
        case ::CryptoResponse::kReleaseSharedBuffer: payload = &response.release_shared_buffer(); break;
        default: break;
    }
    if (payload == nullptr) return {};
    std::string serialized;
    payload->SerializeToString(&serialized);
    return toBytes(serialized);
}

// ---------------------------------------------------------------------------
// Errors
// ---------------------------------------------------------------------------

CryptoError fromProto(::CryptoError error) {
    return static_cast<CryptoError>(static_cast<int32_t>(error));
}

::CryptoError toProto(CryptoError error) {
    return static_cast<::CryptoError>(static_cast<int32_t>(error));
}

} // namespace adapter
} // namespace crypto
} // namespace firebolt
