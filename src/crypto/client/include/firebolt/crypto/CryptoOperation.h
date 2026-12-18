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

#include "Errors.h"
#include "Types.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>

namespace firebolt {
namespace crypto {

/**
 * @brief Base class for all async crypto operations.
 *
 * Provides the common async machinery: success callback (raw payload bytes),
 * error callback, synchronous wait with timeout, completion query, and error
 * retrieval. Typed operation classes derive from this and add a type-safe
 * Then() overload for their specific result type.
 *
 * Operation objects are lightweight handles: copies share the same underlying
 * operation. The last handle may be destroyed before the operation completes;
 * the operation still runs to completion.
 *
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API CryptoOperation {
public:
    virtual ~CryptoOperation() = default;

    /**
     * @brief Registers a callback invoked with the raw serialized result
     * payload when the operation completes successfully.
     * Typed subclasses hide this behind a typed Then() overload.
     * @param callback Callback receiving the raw result payload.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    virtual bool Then(std::function<void(const uint8_t* data, size_t size)> callback) = 0;

    /**
     * @brief Registers a callback invoked with the CryptoError when the
     * operation fails. Gateway-reported errors are passed through unchanged.
     * @param callback Callback receiving the CryptoError.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    virtual bool OnError(std::function<void(CryptoError error)> callback) = 0;

    /**
     * @brief Blocks until the operation completes or the timeout expires.
     * @param outData Buffer receiving the raw serialized result payload.
     * @param outSize In: capacity of outData; Out: bytes written.
     * @param timeoutMs Maximum wait time in milliseconds.
     * @retval true The operation completed successfully and outData was filled.
     * @retval false The operation timed out, failed, or outData was too small.
     */
    virtual bool get(uint8_t* outData, size_t* outSize, uint32_t timeoutMs) = 0;

    /**
     * @brief Completion query.
     * @retval true The operation has completed (success or failure).
     * @retval false The operation is still pending.
     */
    virtual bool isComplete() const = 0;

    /**
     * @brief Error retrieval.
     * @return The CryptoError if the operation failed; nullopt otherwise or
     *         while the operation is still pending.
     */
    virtual std::optional<CryptoError> getError() const = 0;
};

// ---------------------------------------------------------------------------
// Typed operation classes
//
// Each class is a concrete CryptoOperation handle returned by value from
// IFireboltCrypto. It delegates the base machinery to an internal operation
// implementation and adds a typed Then() callback for its result type.
//
// The delegate overrides are declared here and defined out-of-line in
// CryptoOperation.cpp: inline definitions in a public header would freeze the
// implementation into every caller (ABI rule CPP11).
// ---------------------------------------------------------------------------

#define FIREBOLT_CRYPTO_OPERATION_DELEGATES(ClassName)                        \
public:                                                                       \
    ClassName() = default;                                                    \
    explicit ClassName(std::shared_ptr<CryptoOperation> impl)                 \
        : m_impl(std::move(impl)) {}                                          \
    bool Then(std::function<void(const uint8_t* data, size_t size)> callback) \
        override;                                                             \
    bool OnError(std::function<void(CryptoError error)> callback) override;    \
    bool get(uint8_t* outData, size_t* outSize, uint32_t timeoutMs) override;  \
    bool isComplete() const override;                                         \
    std::optional<CryptoError> getError() const override;                     \
private:                                                                      \
    std::shared_ptr<CryptoOperation> m_impl;

/**
 * @brief Operation returned by IFireboltCrypto::loadKey().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API LoadKeyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(LoadKeyOperation)
public:
    /**
     * @brief Type-safe success callback receiving LoadKeyResult.
     * @param callback Callback receiving the LoadKeyResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const LoadKeyResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::keyExists().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API KeyExistsOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(KeyExistsOperation)
public:
    /**
     * @brief Type-safe success callback receiving KeyExistsResult.
     * @param callback Callback receiving the KeyExistsResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const KeyExistsResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::unloadKey().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API UnloadKeyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(UnloadKeyOperation)
public:
    /**
     * @brief Type-safe success callback; no result payload.
     * @param callback Callback invoked on success.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void()> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::flushKeys().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API FlushKeysOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(FlushKeysOperation)
public:
    /**
     * @brief Type-safe success callback; no result payload.
     * @param callback Callback invoked on success.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void()> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::generateKeyPair().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API GenerateKeyPairOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(GenerateKeyPairOperation)
public:
    /**
     * @brief Type-safe success callback receiving GenerateKeyPairResult.
     * @param callback Callback receiving the GenerateKeyPairResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const GenerateKeyPairResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::deriveSessionKeys().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API DeriveSessionKeysOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(DeriveSessionKeysOperation)
public:
    /**
     * @brief Type-safe success callback receiving DeriveSessionKeysResult.
     * @param callback Callback receiving the DeriveSessionKeysResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const DeriveSessionKeysResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::generateKey().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API GenerateKeyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(GenerateKeyOperation)
public:
    /**
     * @brief Type-safe success callback receiving GenerateKeyResult.
     * @param callback Callback receiving the GenerateKeyResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const GenerateKeyResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::getKeyInfo().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API GetKeyInfoOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(GetKeyInfoOperation)
public:
    /**
     * @brief Type-safe success callback receiving GetKeyInfoResult.
     * @param callback Callback receiving the GetKeyInfoResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const GetKeyInfoResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::importKey().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API ImportKeyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(ImportKeyOperation)
public:
    /**
     * @brief Type-safe success callback receiving ImportKeyResult.
     * @param callback Callback receiving the ImportKeyResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const ImportKeyResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::exportKey().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API ExportKeyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(ExportKeyOperation)
public:
    /**
     * @brief Type-safe success callback receiving ExportKeyResult.
     * @param callback Callback receiving the ExportKeyResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const ExportKeyResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::generateRandom().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API GenerateRandomOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(GenerateRandomOperation)
public:
    /**
     * @brief Type-safe success callback receiving GenerateRandomResult.
     * @param callback Callback receiving the GenerateRandomResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const GenerateRandomResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::sign().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API SignOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(SignOperation)
public:
    /**
     * @brief Type-safe success callback receiving SignResult.
     * @param callback Callback receiving the SignResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const SignResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::verify().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API VerifyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(VerifyOperation)
public:
    /**
     * @brief Type-safe success callback; argument is true when the signature is valid.
     * @param callback Callback receiving the verification result.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(bool valid)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::encrypt().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API EncryptOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(EncryptOperation)
public:
    /**
     * @brief Type-safe success callback receiving EncryptResult.
     * @param callback Callback receiving the EncryptResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const EncryptResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::decrypt().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API DecryptOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(DecryptOperation)
public:
    /**
     * @brief Type-safe success callback receiving DecryptResult.
     * @param callback Callback receiving the DecryptResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const DecryptResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::allocateSharedBuffer().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API AllocateSharedBufferOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(AllocateSharedBufferOperation)
public:
    /**
     * @brief Type-safe success callback receiving AllocateSharedBufferResult.
     * @param callback Callback receiving the AllocateSharedBufferResult.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void(const AllocateSharedBufferResult& result)> callback);
};

/**
 * @brief Operation returned by IFireboltCrypto::releaseSharedBuffer().
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API ReleaseSharedBufferOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(ReleaseSharedBufferOperation)
public:
    /**
     * @brief Type-safe success callback; no result payload.
     * @param callback Callback invoked on success.
     * @retval true The callback was registered.
     * @retval false The operation handle is empty; the callback was not registered.
     */
    bool Then(std::function<void()> callback);
};

#undef FIREBOLT_CRYPTO_OPERATION_DELEGATES

} // namespace crypto
} // namespace firebolt
