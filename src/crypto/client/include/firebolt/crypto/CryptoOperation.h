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
 */
class FIREBOLT_CRYPTO_API CryptoOperation {
public:
    virtual ~CryptoOperation() = default;

    /**
     * @brief Registers a callback invoked with the raw serialized result
     * payload when the operation completes successfully.
     * Typed subclasses hide this behind a typed Then() overload.
     */
    virtual void Then(std::function<void(const uint8_t* data, size_t size)> callback) = 0;

    /**
     * @brief Registers a callback invoked with the CryptoError when the
     * operation fails. Gateway-reported errors are passed through unchanged.
     */
    virtual void OnError(std::function<void(CryptoError error)> callback) = 0;

    /**
     * @brief Blocks until the operation completes or the timeout expires.
     * @param outData Buffer receiving the raw serialized result payload.
     * @param outSize In: capacity of outData; Out: bytes written.
     * @param timeoutMs Maximum wait time in milliseconds.
     * @return true on success, false on timeout or failure.
     */
    virtual bool get(uint8_t* outData, size_t* outSize, uint32_t timeoutMs) = 0;

    /** @brief true once the operation has completed (success or failure). */
    virtual bool isComplete() const = 0;

    /** @brief The CryptoError if the operation failed; nullopt otherwise. */
    virtual std::optional<CryptoError> getError() const = 0;
};

// ---------------------------------------------------------------------------
// Typed operation classes
//
// Each class is a concrete CryptoOperation handle returned by value from
// IFireboltCrypto. It delegates the base machinery to an internal operation
// implementation and adds a typed Then() callback for its result type.
// ---------------------------------------------------------------------------

#define FIREBOLT_CRYPTO_OPERATION_DELEGATES(ClassName)                        \
public:                                                                       \
    ClassName() = default;                                                    \
    explicit ClassName(std::shared_ptr<CryptoOperation> impl)                 \
        : m_impl(std::move(impl)) {}                                          \
    void Then(std::function<void(const uint8_t* data, size_t size)> callback) \
        override {                                                            \
        if (m_impl) m_impl->Then(std::move(callback));                        \
    }                                                                         \
    void OnError(std::function<void(CryptoError error)> callback) override {   \
        if (m_impl) m_impl->OnError(std::move(callback));                     \
    }                                                                         \
    bool get(uint8_t* outData, size_t* outSize, uint32_t timeoutMs) override { \
        return m_impl && m_impl->get(outData, outSize, timeoutMs);             \
    }                                                                         \
    bool isComplete() const override {                                        \
        return m_impl && m_impl->isComplete();                                \
    }                                                                         \
    std::optional<CryptoError> getError() const override {                    \
        if (!m_impl) return CryptoError::OPERATION_FAILED;                    \
        return m_impl->getError();                                            \
    }                                                                         \
private:                                                                      \
    std::shared_ptr<CryptoOperation> m_impl;

/** Operation returned by IFireboltCrypto::loadKey(). */
class FIREBOLT_CRYPTO_API LoadKeyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(LoadKeyOperation)
public:
    /** Type-safe success callback receiving LoadKeyResult. */
    void Then(std::function<void(const LoadKeyResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::keyExists(). */
class FIREBOLT_CRYPTO_API KeyExistsOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(KeyExistsOperation)
public:
    void Then(std::function<void(const KeyExistsResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::unloadKey(). */
class FIREBOLT_CRYPTO_API UnloadKeyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(UnloadKeyOperation)
public:
    void Then(std::function<void()> callback);
};

/** Operation returned by IFireboltCrypto::flushKeys(). */
class FIREBOLT_CRYPTO_API FlushKeysOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(FlushKeysOperation)
public:
    void Then(std::function<void()> callback);
};

/** Operation returned by IFireboltCrypto::generateKeyPair(). */
class FIREBOLT_CRYPTO_API GenerateKeyPairOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(GenerateKeyPairOperation)
public:
    void Then(std::function<void(const GenerateKeyPairResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::deriveSessionKeys(). */
class FIREBOLT_CRYPTO_API DeriveSessionKeysOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(DeriveSessionKeysOperation)
public:
    void Then(std::function<void(const DeriveSessionKeysResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::generateKey(). */
class FIREBOLT_CRYPTO_API GenerateKeyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(GenerateKeyOperation)
public:
    void Then(std::function<void(const GenerateKeyResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::getKeyInfo(). */
class FIREBOLT_CRYPTO_API GetKeyInfoOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(GetKeyInfoOperation)
public:
    void Then(std::function<void(const GetKeyInfoResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::importKey(). */
class FIREBOLT_CRYPTO_API ImportKeyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(ImportKeyOperation)
public:
    void Then(std::function<void(const ImportKeyResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::exportKey(). */
class FIREBOLT_CRYPTO_API ExportKeyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(ExportKeyOperation)
public:
    void Then(std::function<void(const ExportKeyResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::generateRandom(). */
class FIREBOLT_CRYPTO_API GenerateRandomOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(GenerateRandomOperation)
public:
    void Then(std::function<void(const GenerateRandomResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::sign(). */
class FIREBOLT_CRYPTO_API SignOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(SignOperation)
public:
    void Then(std::function<void(const SignResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::verify(). */
class FIREBOLT_CRYPTO_API VerifyOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(VerifyOperation)
public:
    /** Type-safe success callback; argument is true when the signature is valid. */
    void Then(std::function<void(bool valid)> callback);
};

/** Operation returned by IFireboltCrypto::encrypt(). */
class FIREBOLT_CRYPTO_API EncryptOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(EncryptOperation)
public:
    void Then(std::function<void(const EncryptResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::decrypt(). */
class FIREBOLT_CRYPTO_API DecryptOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(DecryptOperation)
public:
    void Then(std::function<void(const DecryptResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::allocateSharedBuffer(). */
class FIREBOLT_CRYPTO_API AllocateSharedBufferOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(AllocateSharedBufferOperation)
public:
    void Then(std::function<void(const AllocateSharedBufferResult& result)> callback);
};

/** Operation returned by IFireboltCrypto::releaseSharedBuffer(). */
class FIREBOLT_CRYPTO_API ReleaseSharedBufferOperation : public CryptoOperation {
    FIREBOLT_CRYPTO_OPERATION_DELEGATES(ReleaseSharedBufferOperation)
public:
    void Then(std::function<void()> callback);
};

#undef FIREBOLT_CRYPTO_OPERATION_DELEGATES

} // namespace crypto
} // namespace firebolt
