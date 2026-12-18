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

namespace firebolt {
namespace crypto {

namespace {

// Wire format: CryptoRequest/CryptoResponse payloads travel inside the shared
// RpcRequest/RpcResponse envelope (service = RPC_SERVICE_CRYPTO). The secure
// gateway rejects bare crypto messages, and client_send_request() requires a
// serialized RpcRequest as input.
//
// request_id correlation is NOT usable here: client_send_request() replaces
// request_id/schema_version with clientlib-internal values, so the id echoed
// in RpcResponse cannot be mapped back to an operation. Responses are instead
// matched FIFO, which is safe because dispatch() serializes (enqueue, send)
// and SecureTransport::send() is synchronous.
std::atomic<uint64_t> g_nextRequestId {1};

std::vector<uint8_t> wrapRequest(const std::string& payload) {
    RpcRequest envelope;
    envelope.set_request_id(g_nextRequestId.fetch_add(1));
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

} // namespace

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

    // crypto.proto has no request correlation id and client_send_request()
    // owns RpcRequest.request_id, so responses are matched to pending
    // operations in FIFO order. The (enqueue, send) pair must be serialized
    // so the pending queue order always equals the wire order — otherwise a
    // later send can steal an earlier queued response slot.
    //
    // m_dispatchMutex is recursive because SecureTransport::send() is a
    // synchronous request/response: the response callback (and any user Then
    // callback it triggers) runs re-entrantly on this thread inside send(),
    // and a user callback may legitimately issue another crypto operation.
    bool delivered = false;
    {
        std::lock_guard<std::recursive_mutex> dispatchLock(m_dispatchMutex);
        // Check the lifetime before enqueueing: an expired client must never
        // enter the FIFO queue, where a late response could consume its slot
        // and complete it with a mismatched payload.
        if (!m_lifetime.expired()) {
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_pending.push_back(pending);
            }

            std::string serialized;
            delivered = request.SerializeToString(&serialized) &&
                        m_transport->send(wrapRequest(serialized));

            if (!delivered) {
                // Send failed: drop the queued entry if the response did not
                // already consume it. The error is reported outside the lock.
                std::lock_guard<std::mutex> lock(m_mutex);
                auto it = std::find_if(m_pending.begin(), m_pending.end(),
                                       [&pending](const auto& entry) { return entry == pending; });
                if (it != m_pending.end()) m_pending.erase(it);
            }
        }
    }
    if (delivered) return;

    ::CryptoResponse errorResponse;
    errorResponse.set_error(::CRYPTO_ERROR_OPERATION_FAILED);
    pending->handler(errorResponse);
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
        return;
    }

    std::shared_ptr<PendingOp> pending;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_pending.empty()) return;
        pending = m_pending.front();
        m_pending.pop_front();
    }

    // A success response must carry the payload matching the pending
    // operation; a mismatched or unset oneof would otherwise complete the
    // operation with default-constructed results.
    if (response.error() == ::CRYPTO_ERROR_NONE &&
        static_cast<int>(response.payload_case()) != pending->expectedPayloadCase) {
        response.set_error(::CRYPTO_ERROR_OPERATION_FAILED);
    }
    pending->handler(response);
}

void CryptoClientImpl::failAllPending() {
    std::deque<std::shared_ptr<PendingOp>> pending;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        pending.swap(m_pending);
    }
    for (auto& entry : pending) {
        ::CryptoResponse errorResponse;
        errorResponse.set_error(::CRYPTO_ERROR_OPERATION_FAILED);
        entry->handler(errorResponse);
    }
}

// ---------------------------------------------------------------------------
// Key management
// ---------------------------------------------------------------------------

LoadKeyOperation CryptoClientImpl::loadKey(const LoadKeyRequest& request) {
    using ImplT = TypedOperationImpl<LoadKeyResult, std::function<void(const LoadKeyResult&)>>;
    auto impl = std::make_shared<ImplT>();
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

ExportKeyOperation CryptoClientImpl::exportKey(uint32_t keyId, std::optional<ImportExportType> type) {
    using ImplT = TypedOperationImpl<ExportKeyResult, std::function<void(const ExportKeyResult&)>>;
    auto impl = std::make_shared<ImplT>();
    dispatch(adapter::toProtoExportKey(keyId, type), [impl](const ::CryptoResponse& response) {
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
    dispatch(adapter::toProtoAllocateSharedBuffer(requestedSize),
             [impl](const ::CryptoResponse& response) {
        if (response.error() != ::CRYPTO_ERROR_NONE) {
            impl->completeError(adapter::fromProto(response.error()));
            return;
        }
        auto result = adapter::fromProto(response.allocate_shared_buffer());
        if (!result.buffer.isOpen()) {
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
