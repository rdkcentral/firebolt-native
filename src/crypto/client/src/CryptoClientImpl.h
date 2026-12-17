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

class CryptoClientImpl : public IFireboltCrypto {
public:
    explicit CryptoClientImpl(std::shared_ptr<IFireboltBufferTransport> transport,
                              std::weak_ptr<int> lifetime);
    ~CryptoClientImpl() override;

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

private:
    struct PendingOp {
        std::function<void(const ::CryptoResponse&)> handler;
    };

    /**
     * Serializes the request, queues the response handler, and sends it.
     * crypto.proto has no request correlation id, so responses are matched
     * to pending operations in FIFO order.
     */
    void dispatch(::CryptoRequest&& request,
                  std::function<void(const ::CryptoResponse&)> onResponse);

    void handleMessage(const std::vector<uint8_t>& data);
    void failAllPending();

    std::shared_ptr<IFireboltBufferTransport> m_transport;
    // Expires when the owning CryptoClient is destroyed; operations started
    // afterwards fail with OPERATION_FAILED.
    std::weak_ptr<int> m_lifetime;
    std::deque<std::shared_ptr<PendingOp>> m_pending;
    std::mutex m_mutex;
};

} // namespace crypto
} // namespace firebolt
