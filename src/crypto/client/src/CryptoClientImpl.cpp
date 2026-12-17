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

#include <google/protobuf/message.h>

#include <algorithm>

namespace firebolt {
namespace crypto {

CryptoClientImpl::CryptoClientImpl(std::shared_ptr<IFireboltBufferTransport> transport,
                                   std::weak_ptr<int> lifetime)
    : m_transport(std::move(transport))
    , m_lifetime(std::move(lifetime)) {
    m_transport->onMessageReceived(
        [this](const std::vector<uint8_t>& data) { handleMessage(data); });
    m_transport->onConnectionStatusChanged(
        [this](bool connected, const std::string&) {
            if (!connected) failAllPending();
        });
}

CryptoClientImpl::~CryptoClientImpl() = default;

void CryptoClientImpl::dispatch(::CryptoRequest&& request,
                                std::function<void(const ::CryptoResponse&)> onResponse) {
    auto pending = std::make_shared<PendingOp>();
    pending->handler = std::move(onResponse);
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_pending.push_back(pending);
    }

    if (m_lifetime.expired()) {
        ::CryptoResponse errorResponse;
        errorResponse.set_error(::CRYPTO_ERROR_OPERATION_FAILED);
        pending->handler(errorResponse);
        return;
    }

    std::string serialized;
    bool sent = request.SerializeToString(&serialized) &&
                m_transport->send(std::vector<uint8_t>(serialized.begin(), serialized.end()));
    if (sent) return;

    // Send failed: drop the queued entry (if the response did not already
    // consume it) and report OPERATION_FAILED through the normal path.
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = std::find_if(m_pending.begin(), m_pending.end(),
                               [&pending](const auto& entry) { return entry == pending; });
        if (it != m_pending.end()) m_pending.erase(it);
    }
    ::CryptoResponse errorResponse;
    errorResponse.set_error(::CRYPTO_ERROR_OPERATION_FAILED);
    pending->handler(errorResponse);
}

void CryptoClientImpl::handleMessage(const std::vector<uint8_t>& data) {
    ::CryptoResponse response;
    if (!response.ParseFromArray(data.data(), static_cast<int>(data.size()))) {
        return;
    }

    std::shared_ptr<PendingOp> pending;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_pending.empty()) return;
        pending = m_pending.front();
        m_pending.pop_front();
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
