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

#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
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
    ExportKeyOperation exportKey(const ExportKeyRequest& request) override;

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
     * Queues the response handler and the serialized, enveloped request for
     * the sender thread and returns immediately. The sender thread performs
     * the (possibly blocking) transport send off the caller's thread, so
     * operation methods are truly asynchronous even when send() blocks until
     * the response arrives (SecureTransport). Single-sender FIFO ordering
     * keeps wire order equal to pending-queue order for response matching.
     */
    void dispatch(::CryptoRequest&& request,
                  std::function<void(const ::CryptoResponse&)> onResponse);

    /** Sender-thread loop: pops queued requests and calls transport->send(). */
    void senderLoop();

    void handleMessage(const std::vector<uint8_t>& data);

    /**
     * Invokes a pending operation's response handler with exceptions
     * contained. Handlers run on the sender thread (inside transport->send()
     * for synchronous transports), the transport receive callback, and
     * teardown paths; a throwing handler must not escape into any of them.
     */
    void invokeHandler(const std::shared_ptr<PendingOp>& pending,
                       const ::CryptoResponse& response);

    /** A serialized RpcRequest envelope plus the operation it belongs to. */
    struct SendJob {
        std::vector<uint8_t> wire;
        std::shared_ptr<PendingOp> pending;
    };

    std::shared_ptr<IFireboltBufferTransport> m_transport;
    // Expires when the owning CryptoClient is destroyed; operations started
    // afterwards fail with OPERATION_FAILED, and the sender thread exits.
    std::weak_ptr<int> m_lifetime;
    std::deque<std::shared_ptr<PendingOp>> m_pending;
    std::deque<SendJob> m_sendQueue;
    // The pending op whose transport->send() is currently in progress on the
    // sender thread, plus that thread's id. Untagged replies
    // (client_send_request() rewrites request_id and its send is synchronous)
    // are delivered on the sender thread inside send() and belong to this
    // send, not to the front of m_pending.
    std::shared_ptr<PendingOp> m_activeSend;
    std::thread::id m_senderThreadId;
    std::condition_variable m_sendCv;
    std::mutex m_mutex;
};

} // namespace crypto
} // namespace firebolt
