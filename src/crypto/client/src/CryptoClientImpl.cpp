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

#include "CryptoClientImpl.h"

#include "Adapter.h"
#include "OperationImpl.h"

#include "crypto.pb.h"
#include "rpc.pb.h"
#include "ProtocolVersion.h"

#include <google/protobuf/message.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <thread>

namespace firebolt {
namespace crypto {

namespace {

// Wire format: CryptoRequest/CryptoResponse payloads travel inside the shared
// RpcRequest/RpcResponse envelope (service = RPC_SERVICE_CRYPTO). The secure
// gateway rejects bare crypto messages, and client_send_request() requires a
// serialized RpcRequest as input.
//
// Response correlation is two-tiered:
//  - Our request ids carry kOwnRequestIdTag in the high bit. A transport that
//    preserves the envelope (anything but client_send_request(), which
//    rewrites request_id) echoes it back, so the response is matched to the
//    exact pending operation regardless of arrival order.
//  - client_send_request() replaces request_id with small sequential
//    clientlib ids, which never carry the tag. Those fall back to FIFO
//    matching, which stays correct because a single sender thread performs
//    sends in pending-queue order, so wire order always equals queue order.
constexpr uint64_t kOwnRequestIdTag = 1ULL << 63;
std::atomic<uint64_t> g_nextRequestId {1};

uint64_t nextRequestId() {
    return g_nextRequestId.fetch_add(1) | kOwnRequestIdTag;
}

std::vector<uint8_t> wrapRequest(const std::string& payload, uint64_t requestId) {
    RpcRequest envelope;
    envelope.set_request_id(requestId);
    envelope.set_service(RPC_SERVICE_CRYPTO);
    envelope.set_schema_version(EYIL_RPC_SCHEMA_VERSION);
    envelope.set_payload(payload);

    const std::string wire = envelope.SerializeAsString();
    return std::vector<uint8_t>(wire.begin(), wire.end());
}

::CryptoError mapRpcStatus(RpcStatus status) {
    switch (status) {
        case RPC_STATUS_INVALID_REQUEST:
        case RPC_STATUS_MALFORMED_REQUEST:
            return ::CRYPTO_ERROR_INVALID_PARAMETERS;
        default:
            return ::CRYPTO_ERROR_OPERATION_FAILED;
    }
}

// ABI rule CPP13: a request's size member records the caller's struct layout.
// A size smaller than this build's sizeof() means the caller compiled against
// older headers, so reading members could go past the caller's object — the
// operation fails instead. A larger size is tolerated: the implementation
// only reads the members it knows.
template <typename Request>
bool requestLayoutOk(const Request& request) {
    return request.size >= sizeof(Request);
}

} // namespace

void CryptoClientImpl::invokeHandler(const std::shared_ptr<PendingOp>& pending,
                                     const ::CryptoResponse& response) {
    try {
        pending->handler(response);
    } catch (...) {
        // Handler exceptions (e.g. from response adapters) must not escape
        // into transport callbacks or detached threads.
    }
}

CryptoClientImpl::CryptoClientImpl(std::shared_ptr<IFireboltBufferTransport> transport,
                                   std::weak_ptr<int> lifetime)
    : m_transport(std::move(transport))
    , m_lifetime(std::move(lifetime)) {}

void CryptoClientImpl::startTransportCallbacks() {
    std::weak_ptr<CryptoClientImpl> weak = weak_from_this();
    m_transport->onMessageReceived(
        [weak](const std::vector<uint8_t>& data) {
            if (auto self = weak.lock()) self->handleMessage(data);
        });
    m_transport->onConnectionStatusChanged(
        [weak](bool connected, const std::string&) {
            if (auto self = weak.lock()) {
                if (!connected) self->failAllPending();
            }
        });

    // The sender thread performs the possibly blocking transport->send()
    // calls off the caller's thread so operation methods return immediately.
    // It is detached and holds a shared_ptr to this impl: the impl cannot be
    // destroyed while the thread runs, and the thread exits once the
    // lifetime token expires, releasing the last reference if needed.
    std::thread([self = shared_from_this()] { self->senderLoop(); }).detach();
}

CryptoClientImpl::~CryptoClientImpl() {
    // Complete any in-flight operations with OPERATION_FAILED; their handlers
    // own independent state and remain safe to invoke during destruction.
    failAllPending();
}

void CryptoClientImpl::dispatch(::CryptoRequest&& request,
                                std::function<void(const ::CryptoResponse&)> onResponse) {
    auto pending = std::make_shared<PendingOp>();
    pending->handler = std::move(onResponse);
    pending->expectedPayloadCase = static_cast<int>(request.payload_case());
    pending->requestId = nextRequestId();

    std::string serialized;
    if (!request.SerializeToString(&serialized)) {
        ::CryptoResponse errorResponse;
        errorResponse.set_error(::CRYPTO_ERROR_OPERATION_FAILED);
        invokeHandler(pending, errorResponse);
        return;
    }
    SendJob job{wrapRequest(serialized, pending->requestId), pending};

    // The lifetime check and both enqueues are atomic with respect to
    // failAllPending()'s queue drain (all under m_mutex): an operation
    // enqueued after the drain would hang forever or complete against a
    // destroyed client. ~Impl resets the token before draining, so an
    // enqueue that observes a live token is always drained+failed, and one
    // that observes an expired token is never queued. The sender thread pops
    // jobs in this same order, preserving wire order == pending order.
    bool clientAlive;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        clientAlive = !m_lifetime.expired();
        if (clientAlive) {
            m_pending.push_back(pending);
            m_sendQueue.push_back(std::move(job));
        }
    }
    if (!clientAlive) {
        ::CryptoResponse errorResponse;
        errorResponse.set_error(::CRYPTO_ERROR_OPERATION_FAILED);
        invokeHandler(pending, errorResponse);
        return;
    }
    m_sendCv.notify_one();
}

void CryptoClientImpl::senderLoop() {
    // The wait predicate doubles as the shutdown poll: when the owning
    // client is destroyed the lifetime token expires, queued operations have
    // already been failed by failAllPending(), and this thread exits so the
    // impl's last reference can be released.
    constexpr auto kLifetimePoll = std::chrono::milliseconds(50);
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_senderThreadId = std::this_thread::get_id();
    }
    for (;;) {
        SendJob job;
        {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_sendCv.wait_for(lock, kLifetimePoll, [this] {
                return !m_sendQueue.empty() || m_lifetime.expired();
            });
            if (m_lifetime.expired()) {
                m_sendQueue.clear();
                return;
            }
            if (m_sendQueue.empty()) continue;
            job = std::move(m_sendQueue.front());
            m_sendQueue.pop_front();
        }

        // Mark the in-flight send so an untagged reply delivered inside
        // send() (client_send_request() is synchronous) is attributed to
        // this operation rather than to the front of the pending queue.
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_activeSend = job.pending;
        }
        bool delivered = false;
        try {
            delivered = m_transport->send(job.wire);
        } catch (...) {
            // A throwing transport is a failed send. m_activeSend is still
            // cleared below, and the pending check decides whether the job
            // needs failing: its response may already have been delivered
            // inline before the throw.
        }
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_activeSend.reset();
        }
        if (delivered) continue;

        // Send failed: drop the queued entry if the response did not
        // already consume it. The error is reported outside the lock.
        std::shared_ptr<PendingOp> orphaned;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            auto it = std::find_if(m_pending.begin(), m_pending.end(),
                                   [&job](const auto& entry) { return entry == job.pending; });
            if (it != m_pending.end()) {
                orphaned = *it;
                m_pending.erase(it);
            }
        }
        if (orphaned) {
            ::CryptoResponse errorResponse;
            errorResponse.set_error(::CRYPTO_ERROR_OPERATION_FAILED);
            invokeHandler(orphaned, errorResponse);
        }
    }
}

void CryptoClientImpl::handleMessage(const std::vector<uint8_t>& data) {
    RpcResponse envelope;
    if (!envelope.ParseFromArray(data.data(), static_cast<int>(data.size())) ||
        envelope.service() != RPC_SERVICE_CRYPTO) {
        return;
    }

    ::CryptoResponse response;
    if (envelope.status() != RPC_STATUS_OK) {
        response.set_error(mapRpcStatus(envelope.status()));
    } else if (!response.ParseFromString(envelope.payload())) {
        // A well-formed crypto response arrived but its payload is corrupt:
        // consume the pending slot and fail that operation rather than
        // leaving it queued to swallow the next response.
        response.set_error(::CRYPTO_ERROR_OPERATION_FAILED);
    }

    std::shared_ptr<PendingOp> pending;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_pending.empty()) return;
        if (envelope.request_id() & kOwnRequestIdTag) {
            // The transport preserved our request id: match the exact pending
            // operation regardless of arrival order. An unmatched tagged id is
            // a stale response for an already-completed operation - drop it.
            auto it = std::find_if(m_pending.begin(), m_pending.end(),
                                   [&](const auto& entry) {
                                       return entry->requestId == envelope.request_id();
                                   });
            if (it == m_pending.end()) return;
            pending = *it;
            m_pending.erase(it);
        } else if (m_activeSend &&
                   std::this_thread::get_id() == m_senderThreadId) {
            // Untagged ids come from client_send_request(), whose send() is
            // synchronous: a reply delivered on the sender thread inside
            // send() belongs to the in-flight operation, which is normally
            // also the queue front. If that operation was already drained
            // (disconnect or teardown canceled the send), the reply is
            // stale - discard it rather than consuming the next queued,
            // never-sent operation. Untagged replies arriving on any other
            // thread cannot come from client_send_request() and fall through
            // to FIFO.
            auto it = std::find(m_pending.begin(), m_pending.end(), m_activeSend);
            if (it == m_pending.end()) return;
            pending = *it;
            m_pending.erase(it);
        } else {
            // No send in progress (async transports, test mocks): fall back
            // to FIFO, which the single sender keeps aligned with wire order.
            pending = m_pending.front();
            m_pending.pop_front();
        }
    }

    // A success response must carry the payload matching the pending
    // operation; a mismatched or unset oneof would otherwise complete the
    // operation with default-constructed results.
    if (response.error() == ::CRYPTO_ERROR_NONE &&
        static_cast<int>(response.payload_case()) != pending->expectedPayloadCase) {
        response.set_error(::CRYPTO_ERROR_OPERATION_FAILED);
    }
    invokeHandler(pending, response);
}

void CryptoClientImpl::failAllPending() {
    std::deque<std::shared_ptr<PendingOp>> pending;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        pending.swap(m_pending);
        // Drop queued sends too: their operations are being failed now, so
        // transmitting them would be pointless (and impossible once the
        // transport is gone).
        m_sendQueue.clear();
    }
    for (auto& entry : pending) {
        ::CryptoResponse errorResponse;
        errorResponse.set_error(::CRYPTO_ERROR_OPERATION_FAILED);
        invokeHandler(entry, errorResponse);
    }
}

// ---------------------------------------------------------------------------
// Key management
// ---------------------------------------------------------------------------

LoadKeyOperation CryptoClientImpl::loadKey(const LoadKeyRequest& request) {
    using ImplT = TypedOperationImpl<LoadKeyResult, std::function<void(const LoadKeyResult&)>>;
    auto impl = std::make_shared<ImplT>();
    if (!requestLayoutOk(request)) {
        impl->completeError(CryptoError::INVALID_PARAMETERS);
        return LoadKeyOperation(impl);
    }
    dispatch(adapter::toProto(request), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.load_key()),
                       adapter::responsePayloadBytes(response));
    });
    return LoadKeyOperation(impl);
}

KeyExistsOperation CryptoClientImpl::keyExists(const KeyExistsRequest& request) {
    using ImplT = TypedOperationImpl<KeyExistsResult, std::function<void(const KeyExistsResult&)>>;
    auto impl = std::make_shared<ImplT>();
    if (!requestLayoutOk(request)) {
        impl->completeError(CryptoError::INVALID_PARAMETERS);
        return KeyExistsOperation(impl);
    }
    dispatch(adapter::toProto(request), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.key_exists()),
                       adapter::responsePayloadBytes(response));
    });
    return KeyExistsOperation(impl);
}

UnloadKeyOperation CryptoClientImpl::unloadKey(uint32_t keyId) {
    using ImplT = TypedOperationImpl<VoidResult, std::function<void()>>;
    auto impl = std::make_shared<ImplT>();
    dispatch(adapter::toProtoUnloadKey(keyId), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(VoidResult{}, adapter::responsePayloadBytes(response));
    });
    return UnloadKeyOperation(impl);
}

FlushKeysOperation CryptoClientImpl::flushKeys() {
    using ImplT = TypedOperationImpl<VoidResult, std::function<void()>>;
    auto impl = std::make_shared<ImplT>();
    dispatch(adapter::toProtoFlushKeys(), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(VoidResult{}, adapter::responsePayloadBytes(response));
    });
    return FlushKeysOperation(impl);
}

// ---------------------------------------------------------------------------
// Key generation and derivation
// ---------------------------------------------------------------------------

GenerateKeyPairOperation CryptoClientImpl::generateKeyPair(const GenerateKeyPairRequest& request) {
    using ImplT = TypedOperationImpl<GenerateKeyPairResult,
                                     std::function<void(const GenerateKeyPairResult&)>>;
    auto impl = std::make_shared<ImplT>();
    // Nested parameter structs carry their own size stamps; each engaged
    // level must also cover this build's layout before it is read.
    const bool layoutOk =
        requestLayoutOk(request) &&
        (!request.parameters.has_value() ||
         (request.parameters->size >= sizeof(GenerateKeyPairParameters) &&
          (!request.parameters->authDh.has_value() ||
           request.parameters->authDh->size >= sizeof(AuthDhParameters))));
    if (!layoutOk) {
        impl->completeError(CryptoError::INVALID_PARAMETERS);
        return GenerateKeyPairOperation(impl);
    }
    dispatch(adapter::toProto(request), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.generate_key_pair()),
                       adapter::responsePayloadBytes(response));
    });
    return GenerateKeyPairOperation(impl);
}

DeriveSessionKeysOperation CryptoClientImpl::deriveSessionKeys(const DeriveSessionKeysRequest& request) {
    using ImplT = TypedOperationImpl<DeriveSessionKeysResult,
                                     std::function<void(const DeriveSessionKeysResult&)>>;
    auto impl = std::make_shared<ImplT>();
    if (!requestLayoutOk(request)) {
        impl->completeError(CryptoError::INVALID_PARAMETERS);
        return DeriveSessionKeysOperation(impl);
    }
    dispatch(adapter::toProto(request), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.derive_session_keys()),
                       adapter::responsePayloadBytes(response));
    });
    return DeriveSessionKeysOperation(impl);
}

GenerateKeyOperation CryptoClientImpl::generateKey(const GenerateKeyRequest& request) {
    using ImplT = TypedOperationImpl<GenerateKeyResult, std::function<void(const GenerateKeyResult&)>>;
    auto impl = std::make_shared<ImplT>();
    if (!requestLayoutOk(request)) {
        impl->completeError(CryptoError::INVALID_PARAMETERS);
        return GenerateKeyOperation(impl);
    }
    dispatch(adapter::toProto(request), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.generate_key()),
                       adapter::responsePayloadBytes(response));
    });
    return GenerateKeyOperation(impl);
}

GetKeyInfoOperation CryptoClientImpl::getKeyInfo(uint32_t keyId) {
    using ImplT = TypedOperationImpl<GetKeyInfoResult, std::function<void(const GetKeyInfoResult&)>>;
    auto impl = std::make_shared<ImplT>();
    dispatch(adapter::toProtoGetKeyInfo(keyId), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.get_key_info()),
                       adapter::responsePayloadBytes(response));
    });
    return GetKeyInfoOperation(impl);
}

// ---------------------------------------------------------------------------
// Key import/export
// ---------------------------------------------------------------------------

ImportKeyOperation CryptoClientImpl::importKey(const ImportKeyRequest& request) {
    using ImplT = TypedOperationImpl<ImportKeyResult, std::function<void(const ImportKeyResult&)>>;
    auto impl = std::make_shared<ImplT>();
    if (!requestLayoutOk(request)) {
        impl->completeError(CryptoError::INVALID_PARAMETERS);
        return ImportKeyOperation(impl);
    }
    dispatch(adapter::toProto(request), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.import_key()),
                       adapter::responsePayloadBytes(response));
    });
    return ImportKeyOperation(impl);
}

ExportKeyOperation CryptoClientImpl::exportKey(const ExportKeyRequest& request) {
    using ImplT = TypedOperationImpl<ExportKeyResult, std::function<void(const ExportKeyResult&)>>;
    auto impl = std::make_shared<ImplT>();
    if (!requestLayoutOk(request)) {
        impl->completeError(CryptoError::INVALID_PARAMETERS);
        return ExportKeyOperation(impl);
    }
    dispatch(adapter::toProtoExportKey(request), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.export_key()),
                       adapter::responsePayloadBytes(response));
    });
    return ExportKeyOperation(impl);
}

// ---------------------------------------------------------------------------
// Cryptographic operations
// ---------------------------------------------------------------------------

SignOperation CryptoClientImpl::sign(const SignRequest& request) {
    using ImplT = TypedOperationImpl<SignResult, std::function<void(const SignResult&)>>;
    auto impl = std::make_shared<ImplT>();
    if (!requestLayoutOk(request)) {
        impl->completeError(CryptoError::INVALID_PARAMETERS);
        return SignOperation(impl);
    }
    dispatch(adapter::toProto(request), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.sign()),
                       adapter::responsePayloadBytes(response));
    });
    return SignOperation(impl);
}

VerifyOperation CryptoClientImpl::verify(const VerifyRequest& request) {
    using ImplT = TypedOperationImpl<bool, std::function<void(bool)>>;
    auto impl = std::make_shared<ImplT>();
    if (!requestLayoutOk(request)) {
        impl->completeError(CryptoError::INVALID_PARAMETERS);
        return VerifyOperation(impl);
    }
    dispatch(adapter::toProto(request), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.verify()),
                       adapter::responsePayloadBytes(response));
    });
    return VerifyOperation(impl);
}

EncryptOperation CryptoClientImpl::encrypt(const EncryptRequest& request) {
    using ImplT = TypedOperationImpl<EncryptResult, std::function<void(const EncryptResult&)>>;
    auto impl = std::make_shared<ImplT>();
    if (!requestLayoutOk(request)) {
        impl->completeError(CryptoError::INVALID_PARAMETERS);
        return EncryptOperation(impl);
    }
    dispatch(adapter::toProto(request), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.encrypt()),
                       adapter::responsePayloadBytes(response));
    });
    return EncryptOperation(impl);
}

DecryptOperation CryptoClientImpl::decrypt(const DecryptRequest& request) {
    using ImplT = TypedOperationImpl<DecryptResult, std::function<void(const DecryptResult&)>>;
    auto impl = std::make_shared<ImplT>();
    if (!requestLayoutOk(request)) {
        impl->completeError(CryptoError::INVALID_PARAMETERS);
        return DecryptOperation(impl);
    }
    dispatch(adapter::toProto(request), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.decrypt()),
                       adapter::responsePayloadBytes(response));
    });
    return DecryptOperation(impl);
}

// ---------------------------------------------------------------------------
// Random
// ---------------------------------------------------------------------------

GenerateRandomOperation CryptoClientImpl::generateRandom(uint32_t numOfBytes) {
    using ImplT = TypedOperationImpl<GenerateRandomResult,
                                     std::function<void(const GenerateRandomResult&)>>;
    auto impl = std::make_shared<ImplT>();
    dispatch(adapter::toProtoGenerateRandom(numOfBytes), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(adapter::fromProto(response.generate_random()),
                       adapter::responsePayloadBytes(response));
    });
    return GenerateRandomOperation(impl);
}

// ---------------------------------------------------------------------------
// Shared buffer lifecycle
// ---------------------------------------------------------------------------

AllocateSharedBufferOperation CryptoClientImpl::allocateSharedBuffer(uint32_t requestedSize) {
    using ImplT = TypedOperationImpl<AllocateSharedBufferResult,
                                     std::function<void(const AllocateSharedBufferResult&)>>;
    auto impl = std::make_shared<ImplT>();
    auto weakSelf = weak_from_this();
    dispatch(adapter::toProtoAllocateSharedBuffer(requestedSize),
             [impl, weakSelf](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        auto result = adapter::fromProto(response.allocate_shared_buffer());
        if (!result.buffer.isOpen()) {
            // The gateway allocation succeeded but the local mapping failed;
            // release the gateway-side buffer best-effort so repeated
            // failures cannot leak shared memory.
            if (auto self = weakSelf.lock()) {
                const std::string& bufferId = result.buffer.bufferId();
                if (!bufferId.empty()) {
                    // dispatch() only enqueues; the sender thread performs
                    // the send, so this is safe inside the receive callback.
                    self->dispatch(adapter::toProtoReleaseSharedBuffer(bufferId),
                                   [](const ::CryptoResponse&) {});
                }
            }
            impl->completeError(CryptoError::OPERATION_FAILED);
            return;
        }
        impl->complete(std::move(result), adapter::responsePayloadBytes(response));
    });
    return AllocateSharedBufferOperation(impl);
}

ReleaseSharedBufferOperation CryptoClientImpl::releaseSharedBuffer(const std::string& bufferId) {
    using ImplT = TypedOperationImpl<VoidResult, std::function<void()>>;
    auto impl = std::make_shared<ImplT>();
    dispatch(adapter::toProtoReleaseSharedBuffer(bufferId), [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        impl->complete(VoidResult{}, adapter::responsePayloadBytes(response));
    });
    return ReleaseSharedBufferOperation(impl);
}

} // namespace crypto
} // namespace firebolt
