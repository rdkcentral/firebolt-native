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

#include "firebolt/crypto/CryptoClient.h"

#include "CryptoClientImpl.h"
#include "firebolt/crypto/IFireboltCrypto.h"

namespace firebolt {
namespace crypto {

class CryptoClient::Impl {
public:
    explicit Impl(std::shared_ptr<IFireboltBufferTransport> transport)
        : lifetime(std::make_shared<int>(0))
        , crypto(std::make_shared<CryptoClientImpl>(std::move(transport), lifetime)) {}

    std::shared_ptr<int> lifetime;
    std::shared_ptr<IFireboltCrypto> crypto;
};

CryptoClient::CryptoClient(std::shared_ptr<IFireboltBufferTransport> transport)
    : m_impl(std::make_unique<Impl>(std::move(transport))) {}

CryptoClient::~CryptoClient() = default;

std::shared_ptr<IFireboltCrypto> CryptoClient::getCryptoInterfaceV1() {
    if (auto cached = m_v1Interface.lock()) {
        return cached;
    }
    auto iface = m_impl->crypto;
    m_v1Interface = iface;
    return iface;
}

} // namespace crypto
} // namespace firebolt
