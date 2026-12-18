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

#include "Export.h"

#include "CryptoOperation.h"
#include "Types.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace firebolt {
namespace crypto {

/**
 * @brief Version 1 crypto interface.
 *
 * All operations are asynchronous: each returns an operation object that
 * completes via Then()/OnError() callbacks or a blocking get() with timeout.
 * Errors are reported as CryptoError values passed through from the gateway.
 *
 * Obtain an instance via CryptoClient::getCryptoInterfaceV1(). The interface
 * becomes invalid when the CryptoClient is destroyed.
 *
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API IFireboltCrypto {
public:
    virtual ~IFireboltCrypto() = default;

protected:
    IFireboltCrypto() = default;

public:
    IFireboltCrypto(const IFireboltCrypto&) = delete;
    IFireboltCrypto& operator=(const IFireboltCrypto&) = delete;
    IFireboltCrypto(IFireboltCrypto&&) = delete;
    IFireboltCrypto& operator=(IFireboltCrypto&&) = delete;

    // -- Key management ----------------------------------------------------

    /**
     * @brief Loads a pre-provisioned key into the secure environment.
     * @param request LoadKeyRequest (keyName locator, optional provisionType).
     * @return Operation yielding LoadKeyResult with the key ID.
     */
    virtual LoadKeyOperation loadKey(const LoadKeyRequest& request) = 0;

    /**
     * @brief Checks whether a key exists in the secure environment.
     * @param request KeyExistsRequest (keyName locator).
     * @return Operation yielding KeyExistsResult.
     */
    virtual KeyExistsOperation keyExists(const KeyExistsRequest& request) = 0;

    /**
     * @brief Unloads a key from the secure environment.
     * @param keyId Key ID to unload.
     * @return Operation completing when the key is unloaded.
     */
    virtual UnloadKeyOperation unloadKey(uint32_t keyId) = 0;

    /**
     * @brief Flushes all keys from the secure environment.
     * @return Operation completing when all keys are flushed.
     */
    virtual FlushKeysOperation flushKeys() = 0;

    // -- Key generation and derivation --------------------------------------

    /**
     * @brief Generates a key pair (e.g., for Diffie-Hellman).
     * @param request GenerateKeyPairRequest (optional algorithm and parameters).
     * @return Operation yielding GenerateKeyPairResult with private/public key IDs.
     */
    virtual GenerateKeyPairOperation generateKeyPair(const GenerateKeyPairRequest& request) = 0;

    /**
     * @brief Derives session keys from a key pair for secure communication.
     * @param request DeriveSessionKeysRequest.
     * @return Operation yielding DeriveSessionKeysResult with derived key IDs.
     */
    virtual DeriveSessionKeysOperation deriveSessionKeys(const DeriveSessionKeysRequest& request) = 0;

    /**
     * @brief Generates a symmetric key.
     * @param request GenerateKeyRequest (keyParam algorithm, optional keyUsage).
     * @return Operation yielding GenerateKeyResult with the key ID.
     */
    virtual GenerateKeyOperation generateKey(const GenerateKeyRequest& request) = 0;

    /**
     * @brief Gets information about a key.
     * @param keyId Key ID to query.
     * @return Operation yielding GetKeyInfoResult.
     */
    virtual GetKeyInfoOperation getKeyInfo(uint32_t keyId) = 0;

    // -- Key import/export ---------------------------------------------------

    /**
     * @brief Imports a key from a blob.
     * @param request ImportKeyRequest (keyType, optional importExportType, keyBlob).
     * @return Operation yielding ImportKeyResult with the key ID.
     */
    virtual ImportKeyOperation importKey(const ImportKeyRequest& request) = 0;

    /**
     * @brief Exports a key as a blob.
     * @param keyId Key ID to export.
     * @param type Optional import/export type (protected or clear).
     * @return Operation yielding ExportKeyResult with the key blob.
     */
    virtual ExportKeyOperation exportKey(uint32_t keyId, std::optional<ImportExportType> type) = 0;

    // -- Cryptographic operations --------------------------------------------

    /**
     * @brief Signs data using HMAC. Input is read from the shared buffer at
     * inputDataOffset/inputDataLength; the signature is written into the
     * buffer and its location returned in SignResult.
     * @param request SignRequest (buffer, algorithm, keyId, digestAlgorithm, offsets).
     * @return Operation yielding SignResult with the signature offset/length.
     */
    virtual SignOperation sign(const SignRequest& request) = 0;

    /**
     * @brief Verifies a signature using HMAC.
     * @param request VerifyRequest (buffer, algorithm, keyId, expectedSignature region).
     * @return Operation whose Then callback receives true when valid.
     */
    virtual VerifyOperation verify(const VerifyRequest& request) = 0;

    /**
     * @brief Encrypts data using AES-CBC. Input is read from the shared
     * buffer; encrypted output location is returned in EncryptResult.
     * @param request EncryptRequest (buffer, cipherAlgorithm, keyId, input region, optional initData).
     * @return Operation yielding EncryptResult with the ciphertext offset/length.
     */
    virtual EncryptOperation encrypt(const EncryptRequest& request) = 0;

    /**
     * @brief Decrypts data using AES-CBC. Encrypted input is read from the
     * shared buffer; decrypted output location is returned in DecryptResult.
     * @param request DecryptRequest (buffer, algorithm, keyId, initData/encryptedData regions).
     * @return Operation yielding DecryptResult with the plaintext offset/length.
     */
    virtual DecryptOperation decrypt(const DecryptRequest& request) = 0;

    // -- Random ----------------------------------------------------------------

    /**
     * @brief Generates cryptographically secure random bytes.
     * @param numOfBytes Number of random bytes to generate.
     * @return Operation yielding GenerateRandomResult with the random bytes.
     */
    virtual GenerateRandomOperation generateRandom(uint32_t numOfBytes) = 0;

    // -- Shared buffer lifecycle ------------------------------------------------

    /**
     * @brief Allocates a shared memory buffer for large data transfers.
     * @param requestedSize Requested buffer size in bytes.
     * @return Operation yielding AllocateSharedBufferResult with a ready-to-use
     *         SharedBuffer (opened and mapped).
     */
    virtual AllocateSharedBufferOperation allocateSharedBuffer(uint32_t requestedSize) = 0;

    /**
     * @brief Releases a shared memory buffer on the gateway.
     * @param bufferId Buffer ID returned by allocateSharedBuffer.
     * @return Operation completing when the buffer is released.
     */
    virtual ReleaseSharedBufferOperation releaseSharedBuffer(const std::string& bufferId) = 0;
};

} // namespace crypto
} // namespace firebolt
