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

#pragma once

#include "SharedBuffer.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace firebolt {
namespace crypto {

// ---------------------------------------------------------------------------
// Enumerations (values match crypto.proto exactly)
// ---------------------------------------------------------------------------

/**
 * @brief Type of key provisioning.
 * @since 0.1.0
 */
enum class ProvisionType : int32_t {
    UNSPECIFIED = 0,
    PRE_PROVISIONED_GLOBAL = 1,
};

/**
 * @brief Signature algorithm.
 * @since 0.1.0
 */
enum class SignatureAlgorithm : int32_t {
    UNSPECIFIED = 0,
    HMAC = 1,
};

/**
 * @brief Digest algorithm.
 * @since 0.1.0
 */
enum class DigestAlgorithm : int32_t {
    UNSPECIFIED = 0,
    SHA256 = 1,
};

/**
 * @brief Key pair generation algorithm.
 * @since 0.1.0
 */
enum class KeyPairAlgorithm : int32_t {
    UNSPECIFIED = 0,
    AUTH_DH = 1,
};

/**
 * @brief Type of cryptographic key.
 * @since 0.1.0
 */
enum class KeyType : int32_t {
    UNSPECIFIED = 0,
    PUBLIC = 1,
    PRIVATE = 2,
    SYMMETRIC = 3,
};

/**
 * @brief Key usage permissions.
 * @since 0.1.0
 */
enum class KeyUsage : int32_t {
    UNSPECIFIED = 0,
    ENCRYPT = 1,
    DECRYPT = 2,
    SIGN = 3,
    VERIFY = 4,
    DERIVE = 5,
    WRAP = 6,
    UNWRAP = 7,
};

/**
 * @brief Key algorithm.
 * @since 0.1.0
 */
enum class KeyAlgorithm : int32_t {
    UNSPECIFIED = 0,
    AES_CBC = 1,
    AES_CTR = 2,
    SHA256 = 3,
    SHA384 = 4,
    SHA512 = 5,
    NFLXDH = 6,
    DH = 7,
};

/**
 * @brief Algorithm for generating symmetric keys.
 * @since 0.1.0
 */
enum class GenerateKeyAlgorithm : int32_t {
    UNSPECIFIED = 0,
    AES128 = 1,
    AES256 = 2,
    HMAC128 = 3,
    HMAC160 = 4,
    HMAC256 = 5,
};

/**
 * @brief Type of key import/export.
 * @since 0.1.0
 */
enum class ImportExportType : int32_t {
    UNSPECIFIED = 0,
    PROTECTED = 1,
    CLEAR = 2,
};

/**
 * @brief Cipher algorithm.
 * @since 0.1.0
 */
enum class CipherAlgorithm : int32_t {
    UNSPECIFIED = 0,
    AES_CBC = 1,
};

// ---------------------------------------------------------------------------
// Request types
// ---------------------------------------------------------------------------

/**
 * @brief Parameters for AUTH_DH key pair generation.
 * @since 0.1.0
 */
struct AuthDhParameters {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(AuthDhParameters);
    /** DH prime modulus, most-significant byte first. */
    std::vector<uint8_t> primeP;
    /** DH generator. */
    uint32_t generatorG = 0;
};

/**
 * @brief Algorithm-specific parameters for generateKeyPair (mirrors proto oneof).
 * @since 0.1.0
 */
struct GenerateKeyPairParameters {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(GenerateKeyPairParameters);
    std::optional<AuthDhParameters> authDh;
};

/**
 * @brief Request for IFireboltCrypto::loadKey().
 * @since 0.1.0
 */
struct LoadKeyRequest {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(LoadKeyRequest);
    /** Key name/locator for the pre-provisioned key (proto: locator). */
    std::string keyName;
    std::optional<ProvisionType> provisionType;
};

/**
 * @brief Request for IFireboltCrypto::keyExists().
 * @since 0.1.0
 */
struct KeyExistsRequest {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(KeyExistsRequest);
    std::string keyName;
};

/**
 * @brief Request for IFireboltCrypto::generateKeyPair().
 * @since 0.1.0
 */
struct GenerateKeyPairRequest {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(GenerateKeyPairRequest);
    std::optional<KeyPairAlgorithm> algorithm;
    std::optional<GenerateKeyPairParameters> parameters;
};

/**
 * @brief Request for IFireboltCrypto::deriveSessionKeys().
 * @since 0.1.0
 */
struct DeriveSessionKeysRequest {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(DeriveSessionKeysRequest);
    KeyPairAlgorithm algorithm = KeyPairAlgorithm::UNSPECIFIED;
    uint32_t privateKeyId = 0;
    /** Peer's public key ID (proto: public_key_id). */
    uint32_t peerPublicKeyId = 0;
    uint32_t derivationKeyId = 0;
};

/**
 * @brief Request for IFireboltCrypto::generateKey().
 * @since 0.1.0
 */
struct GenerateKeyRequest {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(GenerateKeyRequest);
    /** Algorithm for key generation (proto: algorithm). */
    GenerateKeyAlgorithm keyParam = GenerateKeyAlgorithm::UNSPECIFIED;
    /** Allowed key usages; if omitted the platform assumes all usages. */
    std::optional<std::vector<KeyUsage>> keyUsage;
};

/**
 * @brief Request for IFireboltCrypto::importKey().
 * @since 0.1.0
 */
struct ImportKeyRequest {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(ImportKeyRequest);
    KeyType keyType = KeyType::UNSPECIFIED;
    std::optional<ImportExportType> importExportType;
    std::vector<uint8_t> keyBlob;
};

/**
 * @brief Request for IFireboltCrypto::exportKey().
 * @since 0.1.0
 */
struct ExportKeyRequest {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(ExportKeyRequest);
    /** Key ID to export. */
    uint32_t keyId = 0;
    /** Import/export type (protected or clear); optional per proto, gateway applies default when unset. */
    std::optional<ImportExportType> importExportType;
};

/**
 * @brief Request for IFireboltCrypto::sign().
 * @since 0.1.0
 */
struct SignRequest {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(SignRequest);
    /** Shared buffer containing input data; signature is written into it. */
    SharedBuffer buffer;
    SignatureAlgorithm algorithm = SignatureAlgorithm::UNSPECIFIED;
    uint32_t keyId = 0;
    DigestAlgorithm digestAlgorithm = DigestAlgorithm::UNSPECIFIED;
    uint32_t inputDataOffset = 0;
    uint32_t inputDataLength = 0;
};

/**
 * @brief Request for IFireboltCrypto::verify().
 * @since 0.1.0
 */
struct VerifyRequest {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(VerifyRequest);
    SharedBuffer buffer;
    SignatureAlgorithm algorithm = SignatureAlgorithm::UNSPECIFIED;
    uint32_t keyId = 0;
    DigestAlgorithm digestAlgorithm = DigestAlgorithm::UNSPECIFIED;
    uint32_t inputDataOffset = 0;
    uint32_t inputDataLength = 0;
    uint32_t expectedSignatureOffset = 0;
    uint32_t expectedSignatureLength = 0;
};

/**
 * @brief Request for IFireboltCrypto::encrypt().
 * @since 0.1.0
 */
struct EncryptRequest {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(EncryptRequest);
    SharedBuffer buffer;
    CipherAlgorithm cipherAlgorithm = CipherAlgorithm::UNSPECIFIED;
    uint32_t keyId = 0;
    /** Offset of the initialization vector in the buffer (optional). */
    std::optional<uint32_t> initDataOffset;
    /** Length of the initialization vector in the buffer (optional). */
    std::optional<uint32_t> initDataLength;
    uint32_t inputDataOffset = 0;
    uint32_t inputDataLength = 0;
};

/**
 * @brief Request for IFireboltCrypto::decrypt().
 * @since 0.1.0
 */
struct DecryptRequest {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(DecryptRequest);
    SharedBuffer buffer;
    CipherAlgorithm algorithm = CipherAlgorithm::UNSPECIFIED;
    uint32_t keyId = 0;
    uint32_t initDataOffset = 0;
    uint32_t initDataLength = 0;
    uint32_t encryptDataOffset = 0;
    uint32_t encryptDataLength = 0;
};

// ---------------------------------------------------------------------------
// Result types
// ---------------------------------------------------------------------------

/**
 * @brief Result of IFireboltCrypto::loadKey().
 * @since 0.1.0
 */
struct LoadKeyResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(LoadKeyResult);
    uint32_t keyId = 0;
};

/**
 * @brief Result of IFireboltCrypto::keyExists().
 * @since 0.1.0
 */
struct KeyExistsResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(KeyExistsResult);
    bool exists = false;
    uint32_t keyId = 0;
};

/**
 * @brief Result of IFireboltCrypto::generateKeyPair().
 * @since 0.1.0
 */
struct GenerateKeyPairResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(GenerateKeyPairResult);
    uint32_t privateKeyId = 0;
    uint32_t publicKeyId = 0;
};

/**
 * @brief Result of IFireboltCrypto::deriveSessionKeys().
 * @since 0.1.0
 */
struct DeriveSessionKeysResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(DeriveSessionKeysResult);
    uint32_t encryptionKeyId = 0;
    uint32_t hmacKeyId = 0;
    uint32_t wrappingKeyId = 0;
};

/**
 * @brief Result of IFireboltCrypto::generateKey().
 * @since 0.1.0
 */
struct GenerateKeyResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(GenerateKeyResult);
    uint32_t keyId = 0;
};

/**
 * @brief Result of IFireboltCrypto::getKeyInfo().
 * @since 0.1.0
 */
struct GetKeyInfoResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(GetKeyInfoResult);
    KeyType keyType = KeyType::UNSPECIFIED;
    std::vector<KeyUsage> keyUsage;
    KeyAlgorithm keyAlgorithm = KeyAlgorithm::UNSPECIFIED;
};

/**
 * @brief Result of IFireboltCrypto::importKey().
 * @since 0.1.0
 */
struct ImportKeyResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(ImportKeyResult);
    uint32_t keyId = 0;
};

/**
 * @brief Result of IFireboltCrypto::exportKey().
 * @since 0.1.0
 */
struct ExportKeyResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(ExportKeyResult);
    std::vector<uint8_t> keyBlob;
};

/**
 * @brief Result of IFireboltCrypto::generateRandom().
 * @since 0.1.0
 */
struct GenerateRandomResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(GenerateRandomResult);
    std::vector<uint8_t> randomValue;
};

/**
 * @brief Result of IFireboltCrypto::sign().
 * @since 0.1.0
 */
struct SignResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(SignResult);
    uint32_t outputDataOffset = 0;
    uint32_t outputDataLength = 0;
};

/**
 * @brief Result of IFireboltCrypto::encrypt().
 * @since 0.1.0
 */
struct EncryptResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(EncryptResult);
    uint32_t encryptDataOffset = 0;
    uint32_t encryptDataLength = 0;
};

/**
 * @brief Result of IFireboltCrypto::decrypt().
 * @since 0.1.0
 */
struct DecryptResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(DecryptResult);
    uint32_t outputDataOffset = 0;
    uint32_t outputDataLength = 0;
};

/**
 * @brief Result of IFireboltCrypto::allocateSharedBuffer().
 * @since 0.1.0
 */
struct AllocateSharedBufferResult {
    /** Layout stamp recording sizeof of this structure at compile time; used to detect layout mismatches across the boundary (ABI rule CPP13). */
    uint32_t size = sizeof(AllocateSharedBufferResult);
    SharedBuffer buffer;
};

} // namespace crypto
} // namespace firebolt
