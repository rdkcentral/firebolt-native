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

#include "firebolt/IFireboltTextTransport.h"
#include "firebolt/common/FireboltOperation.h"
#include "firebolt/common/FireboltSubscription.h"
#include <memory>
#include <functional>

namespace firebolt {
namespace core {

using common::FireboltOperation;
using common::FireboltSubscription;

/**
 * @brief FireboltClient for text-based JSON-RPC over WebSocket
 *
 * Manages JSON-RPC requests and events over IFireboltTextTransport.
 * Provides Send() for method calls and Subscribe() for event registration.
 */
class FireboltClient {
public:
    explicit FireboltClient(std::shared_ptr<IFireboltTextTransport> transport);
    ~FireboltClient();

    // Disable copy
    FireboltClient(const FireboltClient&) = delete;
    FireboltClient& operator=(const FireboltClient&) = delete;

    // Enable move
    FireboltClient(FireboltClient&&) noexcept = default;
    FireboltClient& operator=(FireboltClient&&) noexcept = default;

    /**
     * @brief Unregisters the receiver and waits for in-flight callbacks to finish
     *
     * Must be called before the client is destroyed if the transport may outlive it.
     * Prevents use-after-free bugs when the transport delivers callbacks after
     * the client is destroyed.
     */
    void shutdown();

    /**
     * @brief Sends a JSON-RPC request
     * @param method JSON-RPC method name
     * @param params Request parameters as JSON string
     * @return FireboltOperation for the request
     */
    FireboltOperation Send(const std::string& method, const std::string& params);

    /**
     * @brief Subscribes to an event
     * @param event JSON-RPC event name
     * @param listener Callback for event notifications (receives JSON string)
     * @return FireboltSubscription for the event
     */
    FireboltSubscription Subscribe(const std::string& event, std::function<void(const std::string&)> listener);

    /**
     * @brief Sends an unsubscribe request to the gateway
     * @param event Event name to unsubscribe from
     * @param gatewayRequestId Request ID to use for the unsubscribe call
     */
    void SendUnsubscribeRequest(const std::string& event, uint64_t gatewayRequestId);

private:
    // Friend declarations for internal wrapper classes (defined in .cpp)
    friend class MessageCallbackWrapper;
    friend class ConnectionCallbackWrapper;
    
    // Private methods for internal use by wrapper classes
    void OnTransportMessage(const std::string& message);
    void OnConnectionStatusChanged(bool connected, const std::string& errorInfo);
    
    std::string BuildJsonRpcRequest(uint64_t requestId, const std::string& method, bool listen);
    
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace core
} // namespace firebolt
