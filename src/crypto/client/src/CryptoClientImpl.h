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

// Private implementation of CryptoClient. Never installed publicly.

#include "firebolt/IFireboltBufferTransport.h"
#include "firebolt/crypto/IFireboltCrypto.h"

#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

class CryptoRequest;
class CryptoResponse;

namespace firebolt {
namespace crypto {

class CryptoClientImpl : public IFireboltCrypto,
                         public std::enable_shared_from_this<CryptoClientImpl> {
public:
    explicit CryptoClientImpl(std::shared_ptr<IFireboltBufferTransport> transport,
                              std::weak_ptr<int> lifetime);
    ~CryptoClientImpl() override;

    /**
     * Registers the transport callbacks. Must be called exactly once after
     * the object is owned by a shared_ptr (weak_from_this() is empty during
     * construction). Callbacks capture a weak reference so they cannot fire
     * into a destroyed instance if the transport outlives this object.
     */
    void startTransportCallbacks();

    // -- IFireboltCrypto ----------------------------------------------------

    LoadKeyOperation loadKey(const LoadKeyRequest& request) override;
    KeyExistsOperation keyExists(const KeyExistsRequest& request) override;
    UnloadKeyOperation unloadKey(uint32_t keyId) override;
    FlushKeysOperation flushKeys() override;

    GenerateKeyPairOperation generateKeyPair(const GenerateKeyPairRequest& request) override;
    DeriveSessionKeysOperation deriveSessionKeys(const DeriveSessionKeysRequest& request) override;
    GenerateKeyOperation generateKey(const GenerateKeyRequest& request) override;
    GetKeyInfoOperation getKeyInfo(uint32_t keyId) override;

    ImportKeyOperation importKey(const ImportKeyRequest& request) override;
    ExportKeyOperation exportKey(uint32_t keyId, std::optional<ImportExportType> type) override;

    SignOperation sign(const SignRequest& request) override;
    VerifyOperation verify(const VerifyRequest& request) override;
    EncryptOperation encrypt(const EncryptRequest& request) override;
    DecryptOperation decrypt(const DecryptRequest& request) override;

    GenerateRandomOperation generateRandom(uint32_t numOfBytes) override;

    AllocateSharedBufferOperation allocateSharedBuffer(uint32_t requestedSize) override;
    ReleaseSharedBufferOperation releaseSharedBuffer(const std::string& bufferId) override;

    /**
     * Completes every pending operation with OPERATION_FAILED. Called when
     * the owning CryptoClient is destroyed so in-flight operations on a
     * retained interface cannot hang or complete after invalidation.
     */
    void failAllPending();

private:
    struct PendingOp {
        std::function<void(const ::CryptoResponse&)> handler;
        // Expected CryptoResponse.payload oneof case (field number). The
        // request/response oneofs in crypto.proto are mirrored field-for-field,
        // so this is captured from CryptoRequest::payload_case() at dispatch.
        int expectedPayloadCase = 0;
        // Tagged RpcRequest.request_id; echoed back verbatim by transports
        // that preserve the envelope (client_send_request() rewrites it).
        uint64_t requestId = 0;
    };

    /**
     * Wraps the request in an RpcRequest envelope (service RPC_SERVICE_CRYPTO)
     * with a tagged request_id, queues the response handler, and sends it.
     * Responses matching a tagged id are correlated exactly; untagged ids
     * (client_send_request() rewrites them) fall back to FIFO, kept correct
     * by the serialized (enqueue, send) pair.
     */
    void dispatch(::CryptoRequest&& request,
                  std::function<void(const ::CryptoResponse&)> onResponse);

    /**
     * Runs dispatch() on a short-lived thread. Required when a send must be
     * triggered from inside the transport receive callback, which must not
     * call transport APIs (IFireboltBufferTransport contract).
     */
    void deferDispatch(::CryptoRequest&& request,
                       std::function<void(const ::CryptoResponse&)> onResponse);

    void handleMessage(const std::vector<uint8_t>& data);

    std::shared_ptr<IFireboltBufferTransport> m_transport;
    // Expires when the owning CryptoClient is destroyed; operations started
    // afterwards fail with OPERATION_FAILED.
    std::weak_ptr<int> m_lifetime;
    std::deque<std::shared_ptr<PendingOp>> m_pending;
    std::mutex m_mutex;
    // Serializes (enqueue, send) pairs so FIFO response matching stays
    // correct under concurrent dispatch. Recursive: transports may deliver
    // responses synchronously inside send(), and user callbacks may issue
    // further operations re-entrantly on the same thread.
    std::recursive_mutex m_dispatchMutex;
};

} // namespace crypto
} // namespace firebolt
