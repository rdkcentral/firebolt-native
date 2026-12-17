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

/** Type of key provisioning. */
enum class ProvisionType : int32_t {
    UNSPECIFIED = 0,
    PRE_PROVISIONED_GLOBAL = 1,
};

/** Signature algorithm. */
enum class SignatureAlgorithm : int32_t {
    UNSPECIFIED = 0,
    HMAC = 1,
};

/** Digest algorithm. */
enum class DigestAlgorithm : int32_t {
    UNSPECIFIED = 0,
    SHA256 = 1,
};

/** Key pair generation algorithm. */
enum class KeyPairAlgorithm : int32_t {
    UNSPECIFIED = 0,
    AUTH_DH = 1,
};

/** Type of cryptographic key. */
enum class KeyType : int32_t {
    UNSPECIFIED = 0,
    PUBLIC = 1,
    PRIVATE = 2,
    SYMMETRIC = 3,
};

/** Key usage permissions. */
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

/** Key algorithm. */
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

/** Algorithm for generating symmetric keys. */
enum class GenerateKeyAlgorithm : int32_t {
    UNSPECIFIED = 0,
    AES128 = 1,
    AES256 = 2,
    HMAC128 = 3,
    HMAC160 = 4,
    HMAC256 = 5,
};

/** Type of key import/export. */
enum class ImportExportType : int32_t {
    UNSPECIFIED = 0,
    PROTECTED = 1,
    CLEAR = 2,
};

/** Cipher algorithm. */
enum class CipherAlgorithm : int32_t {
    UNSPECIFIED = 0,
    AES_CBC = 1,
};

// ---------------------------------------------------------------------------
// Request types
// ---------------------------------------------------------------------------

/** Parameters for AUTH_DH key pair generation. */
struct AuthDhParameters {
    /** DH prime modulus, most-significant byte first. */
    std::vector<uint8_t> primeP;
    /** DH generator. */
    uint32_t generatorG = 0;
};

/** Algorithm-specific parameters for generateKeyPair (mirrors proto oneof). */
struct GenerateKeyPairParameters {
    std::optional<AuthDhParameters> authDh;
};

struct LoadKeyRequest {
    /** Key name/locator for the pre-provisioned key (proto: locator). */
    std::string keyName;
    std::optional<ProvisionType> provisionType;
};

struct KeyExistsRequest {
    std::string keyName;
};

struct GenerateKeyPairRequest {
    std::optional<KeyPairAlgorithm> algorithm;
    std::optional<GenerateKeyPairParameters> parameters;
};

struct DeriveSessionKeysRequest {
    KeyPairAlgorithm algorithm = KeyPairAlgorithm::UNSPECIFIED;
    uint32_t privateKeyId = 0;
    /** Peer's public key ID (proto: public_key_id). */
    uint32_t peerPublicKeyId = 0;
    uint32_t derivationKeyId = 0;
};

struct GenerateKeyRequest {
    /** Algorithm for key generation (proto: algorithm). */
    GenerateKeyAlgorithm keyParam = GenerateKeyAlgorithm::UNSPECIFIED;
    /** Allowed key usages; if omitted the platform assumes all usages. */
    std::optional<std::vector<KeyUsage>> keyUsage;
};

struct ImportKeyRequest {
    KeyType keyType = KeyType::UNSPECIFIED;
    std::optional<ImportExportType> importExportType;
    std::vector<uint8_t> keyBlob;
};

struct SignRequest {
    /** Shared buffer containing input data; signature is written into it. */
    SharedBuffer buffer;
    SignatureAlgorithm algorithm = SignatureAlgorithm::UNSPECIFIED;
    uint32_t keyId = 0;
    DigestAlgorithm digestAlgorithm = DigestAlgorithm::UNSPECIFIED;
    uint32_t inputDataOffset = 0;
    uint32_t inputDataLength = 0;
};

struct VerifyRequest {
    SharedBuffer buffer;
    SignatureAlgorithm algorithm = SignatureAlgorithm::UNSPECIFIED;
    uint32_t keyId = 0;
    DigestAlgorithm digestAlgorithm = DigestAlgorithm::UNSPECIFIED;
    uint32_t inputDataOffset = 0;
    uint32_t inputDataLength = 0;
    uint32_t expectedSignatureOffset = 0;
    uint32_t expectedSignatureLength = 0;
};

struct EncryptRequest {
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

struct DecryptRequest {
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

struct LoadKeyResult {
    uint32_t keyId = 0;
};

struct KeyExistsResult {
    bool exists = false;
    uint32_t keyId = 0;
};

struct GenerateKeyPairResult {
    uint32_t privateKeyId = 0;
    uint32_t publicKeyId = 0;
};

struct DeriveSessionKeysResult {
    uint32_t encryptionKeyId = 0;
    uint32_t hmacKeyId = 0;
    uint32_t wrappingKeyId = 0;
};

struct GenerateKeyResult {
    uint32_t keyId = 0;
};

struct GetKeyInfoResult {
    KeyType keyType = KeyType::UNSPECIFIED;
    std::vector<KeyUsage> keyUsage;
    KeyAlgorithm keyAlgorithm = KeyAlgorithm::UNSPECIFIED;
};

struct ImportKeyResult {
    uint32_t keyId = 0;
};

struct ExportKeyResult {
    std::vector<uint8_t> keyBlob;
};

struct GenerateRandomResult {
    std::vector<uint8_t> randomValue;
};

struct SignResult {
    uint32_t outputDataOffset = 0;
    uint32_t outputDataLength = 0;
};

struct EncryptResult {
    uint32_t encryptDataOffset = 0;
    uint32_t encryptDataLength = 0;
};

struct DecryptResult {
    uint32_t outputDataOffset = 0;
    uint32_t outputDataLength = 0;
};

struct AllocateSharedBufferResult {
    SharedBuffer buffer;
};

} // namespace crypto
} // namespace firebolt
