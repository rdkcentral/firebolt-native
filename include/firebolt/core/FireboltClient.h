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
#include "firebolt/IFireboltBufferTransport.h"
#include "firebolt/common/FireboltOperation.h"
#include "firebolt/common/FireboltSubscription.h"
#include <memory>
#include <functional>
#include <typeinfo>

namespace firebolt {
namespace core {

using common::FireboltOperation;
using common::FireboltSubscription;

/**
 * @brief FireboltClient for JSON-RPC over text or buffer transports
 *
 * Manages JSON-RPC requests and events over IFireboltTextTransport or
 * IFireboltBufferTransport. Provides Send() for method calls and
 * Subscribe() for event registration.
 *
 * When constructed with a buffer transport, outgoing JSON-RPC requests are
 * wrapped in the protobuf RPC envelope and incoming envelopes are unwrapped
 * before JSON-RPC processing, presenting the same string-based interface.
 * Buffer transport support requires a build with Eyil protocol support.
 */
class FireboltClient {
public:
    explicit FireboltClient(std::shared_ptr<IFireboltTextTransport> transport);
    explicit FireboltClient(std::shared_ptr<IFireboltBufferTransport> transport);
    ~FireboltClient();

    // Disable copy and move: transport callbacks capture the client's
    // address, so a moved-from object would leave them dangling.
    FireboltClient(const FireboltClient&) = delete;
    FireboltClient& operator=(const FireboltClient&) = delete;
    FireboltClient(FireboltClient&&) = delete;
    FireboltClient& operator=(FireboltClient&&) = delete;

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
     * @param listener Callback for event notifications (receives JSON string).
     *        Runs on an internal dispatcher thread, never on the transport thread.
     * @return FireboltSubscription for the event
     */
    FireboltSubscription Subscribe(const std::string& event, std::function<void(const std::string&)> listener);

    /**
     * @brief Returns the client's cached interface instance
     *
     * The first call for a given interface type invokes @p factory to create
     * the instance; subsequent calls on the same client return the cached
     * instance. Instances are owned by the client and destroyed when it is
     * destroyed. Safe to call concurrently.
     *
     * Non-template per _meta/common "No Templates at the Library Boundary":
     * callers pass the interface's std::type_info and a factory returning a
     * type-erased std::shared_ptr<void>, then cast the result back to the
     * interface type. Module Get<Module>Handle functions wrap this.
     *
     * @param interfaceType typeid of the interface type (e.g., typeid(IDevice))
     * @param factory Creates the interface instance on first use
     * @return Type-erased shared ownership of the client's instance
     */
    std::shared_ptr<void> GetInterface(const std::type_info& interfaceType,
                                       std::function<std::shared_ptr<void>()> factory);

private:
    // Friend declarations for internal wrapper classes (defined in .cpp)
    friend class MessageCallbackWrapper;
    friend class BufferMessageCallbackWrapper;
    friend class ConnectionCallbackWrapper;

    // Private methods for internal use by wrapper classes
    void OnTransportMessage(const std::string& message);
    void OnBufferTransportMessage(const std::vector<uint8_t>& data);
    void OnConnectionStatusChanged(bool connected, const std::string& errorInfo);

    static std::string BuildJsonRpcRequest(uint64_t requestId, const std::string& method, bool listen);

    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

} // namespace core
} // namespace firebolt
