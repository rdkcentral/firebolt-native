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

#include <memory>

namespace firebolt {

class IFireboltBufferTransport;

namespace crypto {

class IFireboltCrypto;

/**
 * @brief Firebolt Crypto client.
 *
 * Construct with a buffer-based transport (e.g., the secure transport) and
 * obtain a versioned crypto interface via getCryptoInterfaceV1() (and future
 * getCryptoInterfaceV2(), ...).
 *
 * Returned interfaces are cached and shared; they become invalid once this
 * client is destroyed.
 *
 * @since 0.1.0
 */
class FIREBOLT_CRYPTO_API CryptoClient {
public:
    explicit CryptoClient(std::shared_ptr<IFireboltBufferTransport> transport);
    ~CryptoClient();

    CryptoClient(const CryptoClient&) = delete;
    CryptoClient& operator=(const CryptoClient&) = delete;

    /**
     * @brief Returns the version 1 crypto interface.
     *
     * Cached: subsequent calls return the same instance. The returned
     * interface must not be used after this client is destroyed.
     * @return The shared V1 crypto interface.
     */
    std::shared_ptr<IFireboltCrypto> getCryptoInterfaceV1();

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace crypto
} // namespace firebolt
