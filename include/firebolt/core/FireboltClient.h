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
#include "firebolt/common/FireboltObject.h"
#include "firebolt/common/FireboltOperation.h"
#include "firebolt/common/FireboltSubscription.h"
#include "firebolt/common/FireboltModel.h"
#include "firebolt/common/IOperationState.h"
#include "firebolt/common/EventRegistry.h"
#include "firebolt/common/StateFactory.h"
#include <nlohmann/json.hpp>
#include <memory>
#include <functional>
#include <unordered_map>
#include <mutex>
#include <typeindex>

namespace firebolt {
namespace core {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::IOperationState;
using common::EventRegistry;

// Forward declaration for generated interfaces
template<typename T>
using EventCallback = std::function<void(const T&, bool cancelled)>;

// Forward declaration for wrapper
class FireboltClient;

/**
 * @brief Lifetime state for callback wrappers
 *
 * Shared between client and callback wrappers to safely detect client destruction.
 * When the client is destroyed, this state is invalidated, preventing callbacks
 * from accessing destroyed client state.
 */
struct ClientLifetimeState {
    std::atomic<bool> alive{true};
    std::atomic<int> inflightCallbacks{0};
    std::mutex mutex;
    std::condition_variable cv;
};

/**
 * @brief Lifetime-safe wrapper for transport message callbacks
 *
 * Holds a shared lifetime state to safely handle client destruction.
 * The wrapper is held by shared_ptr in the callback, so it outlives the client.
 */
class MessageCallbackWrapper {
public:
    explicit MessageCallbackWrapper(FireboltClient* client, std::shared_ptr<ClientLifetimeState> lifetime)
        : m_client(client)
        , m_lifetime(std::move(lifetime)) {
    }

    void OnMessageReceived(const std::string& message);

private:
    FireboltClient* m_client;
    std::shared_ptr<ClientLifetimeState> m_lifetime;
};

/**
 * @brief Lifetime-safe wrapper for transport connection status callbacks
 *
 * Holds a shared lifetime state to safely handle client destruction.
 * The wrapper is held by shared_ptr in the callback, so it outlives the client.
 */
class ConnectionCallbackWrapper {
public:
    explicit ConnectionCallbackWrapper(FireboltClient* client, std::shared_ptr<ClientLifetimeState> lifetime)
        : m_client(client)
        , m_lifetime(std::move(lifetime)) {
    }

    void OnConnectionStatusChanged(bool connected, const std::string& errorInfo);

private:
    FireboltClient* m_client;
    std::shared_ptr<ClientLifetimeState> m_lifetime;
};

/**
 * @brief FireboltClient for text-based JSON-RPC over WebSocket
 *
 * Manages JSON-RPC requests and events over IFireboltTextTransport.
 * Provides Send<T>() for method calls and Subscribe<T>() for event registration.
 */
class FireboltClient {
public:
    explicit FireboltClient(std::shared_ptr<IFireboltTextTransport> transport);
    ~FireboltClient();

    // Disable copy
    FireboltClient(const FireboltClient&) = delete;
    FireboltClient& operator=(const FireboltClient&) = delete;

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
     * @tparam T Response model type
     * @param method JSON-RPC method name
     * @param params Request parameters as FireboltObject
     * @return FireboltOperation<T> for the request
     */
    template<typename T>
    FireboltOperation<T> Send(const std::string& method, const FireboltObject& params);

    /**
     * @brief Subscribes to an event
     * @tparam T Event model type
     * @param event JSON-RPC event name
     * @param listener Callback for event notifications
     * @return FireboltSubscription for the event
     */
    template<typename T>
    FireboltSubscription Subscribe(const std::string& event, EventCallback<T> listener);

    /**
     * @brief Sends an unsubscribe request to the gateway
     * @param event Event name to unsubscribe from
     * @param gatewayRequestId Request ID to use for the unsubscribe call
     */
    void SendUnsubscribeRequest(const std::string& event, uint64_t gatewayRequestId);

    /**
     * @brief Gets an interface implementation
     * @tparam T Interface type
     * @return Reference to the interface
     */
    template<typename T>
    T& GetInterface();

private:
    friend class MessageCallbackWrapper;
    friend class ConnectionCallbackWrapper;
    
    void OnTransportMessage(const std::string& message);
    void OnConnectionStatusChanged(bool connected, const std::string& errorInfo);
    std::string BuildJsonRpcRequest(uint64_t requestId, const std::string& method, bool listen);

    std::shared_ptr<IFireboltTextTransport> m_transport;
    uint64_t m_nextRequestId;
    std::unordered_map<uint64_t, std::shared_ptr<IOperationState>> m_pendingRequests;
    std::shared_ptr<EventRegistry> m_eventRegistry;
    std::unordered_map<uint64_t, std::string> m_subscriptionMethods;  // Map request ID to event name for failure handling
    std::shared_ptr<ClientLifetimeState> m_lifetimeState;

    // Per-client interface registry using type_index as key and shared_ptr for lifetime management
    // Maps type_index to a shared_ptr that deletes the interface instance
    std::unordered_map<std::type_index, std::shared_ptr<void>> m_interfaceRegistry;

    std::mutex m_mutex;
    bool m_isShutdown = false;
};

// Template implementations
template<typename T>
FireboltOperation<T> FireboltClient::Send(const std::string& method, const FireboltObject& params) {
    uint64_t requestId;
    std::shared_ptr<IOperationState> state;

    // Allocate ID and create state under the lock to prevent ID reuse
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        requestId = m_nextRequestId++;
        state = common::StateFactory::CreateOperationState(requestId);
        m_pendingRequests[requestId] = state;
    }

    // Open transport if disconnected
    if (!m_transport->isConnected()) {
        if (!m_transport->open()) {
            // Connection failed - complete operation with error and remove from map
            std::string errorJson = R"({"error":{"message":"Failed to connect transport"}})";
            state->Complete(errorJson);
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_pendingRequests.erase(requestId);
            }
            return FireboltOperation<T>(state);
        }
    }

    // Build and send JSON-RPC request via transport (outside lock to allow concurrent operations)
    std::string paramsJson = params.toString();
    nlohmann::json paramsObj = nlohmann::json::parse(paramsJson);
    std::string requestJson = BuildJsonRpcRequest(requestId, method, false); // listen=false for normal requests
    // Override params with the actual params for Send requests
    nlohmann::json request = nlohmann::json::parse(requestJson);
    request["params"] = paramsObj;
    requestJson = request.dump();
    if (!m_transport->send(requestJson)) {
        // Send failed - complete operation with error and remove from map
        std::string errorJson = R"({"error":{"message":"Failed to send request"}})";
        state->Complete(errorJson);
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_pendingRequests.erase(requestId);
        }
    }

    // Return wrapper - state ownership shared between map and operation handle
    return FireboltOperation<T>(state);
}

template<typename T>
FireboltSubscription FireboltClient::Subscribe(const std::string& event, EventCallback<T> listener) {
    uint64_t handleId;
    uint64_t gatewayRequestId;

    // Allocate request ID from the same sequence as Send()
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        gatewayRequestId = m_nextRequestId++;
    }

    // Type-erase the callback and add to EventRegistry
    // The callback will parse the JSON string and invoke the typed listener
    auto typeErasedCallback = [listener](const std::string& eventJson) {
        bool cancelled = eventJson.empty(); // Empty JSON indicates cancellation
        if (cancelled) {
            listener(T(), true); // cancelled=true
        } else {
            auto parsed = common::ParseJsonRpcEvent<T>(eventJson);
            if (parsed.IsSuccess()) {
                listener(parsed.Value(), false); // cancelled=false for normal events
            }
        }
    };

    bool needsGatewayCall = m_eventRegistry->AddListener(event, typeErasedCallback, gatewayRequestId, handleId, gatewayRequestId);

    // Open transport if disconnected
    if (!m_transport->isConnected()) {
        if (!m_transport->open()) {
            // Connection failed - cancel the subscription
            m_eventRegistry->CancelSubscription(event);
            return FireboltSubscription(nullptr, "", 0, nullptr); // Return invalid subscription
        }
    }

    // Send subscription request if this is the first listener
    if (needsGatewayCall) {
        // Register the mapping BEFORE sending to handle synchronous responses
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_subscriptionMethods[gatewayRequestId] = event;
        }

        std::string requestJson = BuildJsonRpcRequest(gatewayRequestId, event, true);
        if (!m_transport->send(requestJson)) {
            // Send failed - cancel the subscription and remove mapping
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                m_subscriptionMethods.erase(gatewayRequestId);
            }
            m_eventRegistry->CancelSubscription(event);
            return FireboltSubscription(nullptr, "", 0, nullptr);
        }
    }

    // Create unsubscribe callback that sends the gateway request when the last listener is removed
    auto unsubscribeCallback = [this](const std::string& evt, uint64_t reqId) {
        this->SendUnsubscribeRequest(evt, reqId);
    };

    // Return a subscription handle with the unsubscribe callback
    return FireboltSubscription(m_eventRegistry, event, handleId, unsubscribeCallback);
}

template<typename T>
T& FireboltClient::GetInterface() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::type_index typeIdx(typeid(T));
    auto it = m_interfaceRegistry.find(typeIdx);
    
    if (it != m_interfaceRegistry.end()) {
        // Return existing interface for this client
        return *static_cast<T*>(it->second.get());
    }
    
    // Create new interface instance for this client and cache it with type-specific deleter
    T* instance = new T(*this);
    
    // Use a deleter that captures the correct type
    auto deleter = [](void* ptr) {
        delete static_cast<T*>(ptr);
    };
    
    m_interfaceRegistry[typeIdx] = std::shared_ptr<void>(instance, deleter);
    return *instance;
}

} // namespace core
} // namespace firebolt
