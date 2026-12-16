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

#include "firebolt/core/FireboltClient.h"
#include "firebolt/common/IOperationState.h"
#include "firebolt/common/ISubscriptionState.h"
#include "firebolt/common/StateFactory.h"
#include "firebolt/common/EventRegistry.h"
#include "firebolt/common/Logging.h"
#include <nlohmann/json.hpp>
#include <thread>
#include <chrono>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <condition_variable>

namespace firebolt {
namespace core {

using common::IOperationState;
using common::EventRegistry;
using common::StateFactory;

// Internal implementation details - not exposed in public header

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

struct FireboltClient::Impl {
    std::shared_ptr<IFireboltTextTransport> transport;
    uint64_t nextRequestId;
    std::unordered_map<uint64_t, std::shared_ptr<IOperationState>> pendingRequests;
    std::shared_ptr<EventRegistry> eventRegistry;
    std::unordered_map<uint64_t, std::string> subscriptionMethods;
    std::shared_ptr<ClientLifetimeState> lifetimeState;
    std::mutex mutex;
    bool isShutdown;

    Impl(std::shared_ptr<IFireboltTextTransport> t)
        : transport(std::move(t))
        , nextRequestId(1)
        , eventRegistry(std::make_shared<EventRegistry>())
        , lifetimeState(std::make_shared<ClientLifetimeState>())
        , isShutdown(false) {
    }
};

void MessageCallbackWrapper::OnMessageReceived(const std::string& message) {
    // Check if client is still alive before invoking callback
    // Use the lifetime mutex to make the check+increment atomic
    if (m_lifetime) {
        std::unique_lock<std::mutex> lock(m_lifetime->mutex);
        if (m_lifetime->alive.load()) {
            m_lifetime->inflightCallbacks++;
            // Unlock before invoking the callback to avoid deadlock
            lock.unlock();

            try {
                if (m_client) {
                    m_client->OnTransportMessage(message);
                }
            } catch (...) {
                // Log error but don't crash
            }

            // Re-lock to decrement and notify
            lock.lock();
            m_lifetime->inflightCallbacks--;
            m_lifetime->cv.notify_all();
        }
    }
}

void ConnectionCallbackWrapper::OnConnectionStatusChanged(bool connected, const std::string& errorInfo) {
    // Check if client is still alive before invoking callback
    // Use the lifetime mutex to make the check+increment atomic
    if (m_lifetime) {
        std::unique_lock<std::mutex> lock(m_lifetime->mutex);
        if (m_lifetime->alive.load()) {
            m_lifetime->inflightCallbacks++;
            // Unlock before invoking the callback to avoid deadlock
            lock.unlock();

            try {
                if (m_client) {
                    m_client->OnConnectionStatusChanged(connected, errorInfo);
                }
            } catch (...) {
                // Log error but don't crash
            }

            // Re-lock to decrement and notify
            lock.lock();
            m_lifetime->inflightCallbacks--;
            m_lifetime->cv.notify_all();
        }
    }
}

FireboltClient::FireboltClient(std::shared_ptr<IFireboltTextTransport> transport)
    : m_impl(std::make_unique<Impl>(std::move(transport))) {

    // Register transport callback with lifetime-safe wrapper
    auto callbackWrapper = std::make_shared<MessageCallbackWrapper>(this, m_impl->lifetimeState);
    m_impl->transport->onMessageReceived([callbackWrapper](const std::string& message) {
        callbackWrapper->OnMessageReceived(message);
    });

    // Register connection status callback with lifetime-safe wrapper
    auto connectionCallbackWrapper = std::make_shared<ConnectionCallbackWrapper>(this, m_impl->lifetimeState);
    m_impl->transport->onConnectionStatusChanged([connectionCallbackWrapper](bool connected, const std::string& errorInfo) {
        connectionCallbackWrapper->OnConnectionStatusChanged(connected, errorInfo);
    });
}

FireboltClient::~FireboltClient() {
    shutdown();
}

void FireboltClient::shutdown() {
    // Invalidate lifetime state to prevent new callbacks
    if (m_impl->lifetimeState) {
        m_impl->lifetimeState->alive = false;
    }

    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);
        m_impl->isShutdown = true;
    }

    // Disconnect the transport to stop receiving messages and unregister callbacks
    m_impl->transport->disconnect();

    // Wait for in-flight callbacks to complete
    if (m_impl->lifetimeState) {
        std::unique_lock<std::mutex> lock(m_impl->lifetimeState->mutex);
        m_impl->lifetimeState->cv.wait(lock, [this] {
            return m_impl->lifetimeState->inflightCallbacks == 0;
        });
    }
}

void FireboltClient::OnConnectionStatusChanged(bool connected, const std::string& /* errorInfo */) {
    if (!connected) {
        // Connection lost - cancel all subscriptions and clear request ID mappings
        m_impl->eventRegistry->CancelAll();
        {
            std::lock_guard<std::mutex> lock(m_impl->mutex);
            m_impl->subscriptionMethods.clear();
        }
    }
}

void FireboltClient::OnTransportMessage(const std::string& message) {
    try {
        auto json = nlohmann::json::parse(message);

        // Check if it's a response (has id and result/error)
        if (json.contains("id") && (json.contains("result") || json.contains("error"))) {
            uint64_t id = json["id"];

            std::shared_ptr<IOperationState> operation;
            std::string eventToCancel;
            bool isSubscriptionAck = false;

            {
                std::lock_guard<std::mutex> lock(m_impl->mutex);

                // If we're shutting down, discard the message to avoid use-after-free
                if (m_impl->isShutdown) {
                    return;
                }

                auto reqIt = m_impl->pendingRequests.find(id);
                if (reqIt != m_impl->pendingRequests.end()) {
                    operation = reqIt->second;
                    m_impl->pendingRequests.erase(reqIt);
                }

                // Check if this is a subscription response
                auto subMethodIt = m_impl->subscriptionMethods.find(id);
                if (subMethodIt != m_impl->subscriptionMethods.end()) {
                    eventToCancel = subMethodIt->second;
                    isSubscriptionAck = true;
                }
            }

            if (operation) {
                operation->Complete(message);
            }

            // Cancel subscription if this was a subscription ACK with an error
            // Do this after releasing the lock to avoid deadlock
            if (isSubscriptionAck && !eventToCancel.empty() && json.contains("error")) {
                // Only cancel if the response ID matches the current gateway request ID
                // This prevents delayed error responses from cancelled subscriptions affecting new listeners
                uint64_t currentRequestId = m_impl->eventRegistry->GetGatewayRequestId(eventToCancel);
                if (id == currentRequestId) {
                    m_impl->eventRegistry->CancelSubscription(eventToCancel);
                }
                // Erase the mapping since we've processed this response
                {
                    std::lock_guard<std::mutex> lock(m_impl->mutex);
                    m_impl->subscriptionMethods.erase(id);
                }
            }
        }
        // Check if it's an ID-based event notification (has id, but no result/error)
        else if (json.contains("id") && !json.contains("result") && !json.contains("error")) {
            uint64_t id = json["id"];

            std::string event;
            {
                std::lock_guard<std::mutex> lock(m_impl->mutex);
                auto subMethodIt = m_impl->subscriptionMethods.find(id);
                if (subMethodIt != m_impl->subscriptionMethods.end()) {
                    event = subMethodIt->second;
                }
            }

            // If we found the subscription, validate the ID and deliver the event
            if (!event.empty()) {
                // Validate that the request ID matches the current gateway request ID
                // This prevents delayed events from old subscriptions reaching new listeners
                uint64_t currentRequestId = m_impl->eventRegistry->GetGatewayRequestId(event);
                if (id == currentRequestId) {
                    m_impl->eventRegistry->DeliverEvent(event, message);
                }
                // If the ID doesn't match, this is a stale event from an old subscription
                // Do NOT fall through to method-based routing
            }
            // If no subscription found, check for method-based routing
            else if (json.contains("method") && json.contains("params")) {
                std::string method = json["method"];
                m_impl->eventRegistry->DeliverEvent(method, message);
            }
        }
        // Check if it's a method-based notification (has method and params, no id)
        else if (json.contains("method") && json.contains("params")) {
            std::string method = json["method"];

            // Deliver event through EventRegistry
            m_impl->eventRegistry->DeliverEvent(method, message);
        }
    } catch (const std::exception& e) {
        // Log error but don't crash
    }
}

std::string FireboltClient::BuildJsonRpcRequest(uint64_t requestId, const std::string& method, bool listen) {
    nlohmann::json request;
    request["id"] = requestId;
    request["method"] = method;

    // Build params with listen parameter
    nlohmann::json params;
    params["listen"] = listen;
    request["params"] = params;

    return request.dump();
}

FireboltOperation FireboltClient::Send(const std::string& method, const std::string& params) {
    uint64_t requestId;
    std::shared_ptr<IOperationState> state;

    // Allocate ID and create state under the lock to prevent ID reuse
    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);
        requestId = m_impl->nextRequestId++;
        state = StateFactory::CreateOperationState(requestId);
        m_impl->pendingRequests[requestId] = state;
    }

    // Open transport if disconnected
    if (!m_impl->transport->isConnected()) {
        if (!m_impl->transport->open()) {
            // Connection failed - complete operation with error and remove from map
            std::string errorJson = R"({"error":{"message":"Failed to connect transport"}})";
            state->Complete(errorJson);
            {
                std::lock_guard<std::mutex> lock(m_impl->mutex);
                m_impl->pendingRequests.erase(requestId);
            }
            return FireboltOperation(state);
        }
    }

    // Build and send JSON-RPC request via transport (outside lock to allow concurrent operations)
    std::string requestJson = BuildJsonRpcRequest(requestId, method, false); // listen=false for normal requests
    // Override params with the actual params for Send requests
    nlohmann::json request = nlohmann::json::parse(requestJson);
    request["params"] = nlohmann::json::parse(params);
    requestJson = request.dump();
    
    if (!m_impl->transport->send(requestJson)) {
        // Send failed - complete operation with error and remove from map
        std::string errorJson = R"({"error":{"message":"Failed to send request"}})";
        state->Complete(errorJson);
        {
            std::lock_guard<std::mutex> lock(m_impl->mutex);
            m_impl->pendingRequests.erase(requestId);
        }
    }

    // Return wrapper - state ownership shared between map and operation handle
    return FireboltOperation(state);
}

FireboltSubscription FireboltClient::Subscribe(const std::string& event, std::function<void(const std::string&)> listener) {
    uint64_t handleId;
    uint64_t gatewayRequestId;

    // Allocate request ID from the same sequence as Send()
    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);
        gatewayRequestId = m_impl->nextRequestId++;
    }

    // Add the callback to EventRegistry
    bool needsGatewayCall = m_impl->eventRegistry->AddListener(event, listener, gatewayRequestId, handleId, gatewayRequestId);

    // Open transport if disconnected
    if (!m_impl->transport->isConnected()) {
        if (!m_impl->transport->open()) {
            // Connection failed - cancel the subscription
            m_impl->eventRegistry->CancelSubscription(event);
            return FireboltSubscription(nullptr); // Return invalid subscription
        }
    }

    // Send subscription request if this is the first listener
    if (needsGatewayCall) {
        // Register the mapping BEFORE sending to handle synchronous responses
        {
            std::lock_guard<std::mutex> lock(m_impl->mutex);
            m_impl->subscriptionMethods[gatewayRequestId] = event;
        }

        std::string requestJson = BuildJsonRpcRequest(gatewayRequestId, event, true);
        if (!m_impl->transport->send(requestJson)) {
            // Send failed - cancel the subscription and remove mapping
            {
                std::lock_guard<std::mutex> lock(m_impl->mutex);
                m_impl->subscriptionMethods.erase(gatewayRequestId);
            }
            m_impl->eventRegistry->CancelSubscription(event);
            return FireboltSubscription(nullptr);
        }
    }

    // Create unsubscribe callback that sends the gateway request when the last listener is removed
    auto unsubscribeCallback = [this](const std::string& evt, uint64_t reqId) {
        this->SendUnsubscribeRequest(evt, reqId);
    };

    // Return a subscription handle with the unsubscribe callback
    auto subscriptionState = StateFactory::CreateSubscriptionState(
        m_impl->eventRegistry, event, handleId, unsubscribeCallback);
    return FireboltSubscription(subscriptionState);
}

void FireboltClient::SendUnsubscribeRequest(const std::string& event, uint64_t gatewayRequestId) {
    // Check if we're shutting down
    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);
        if (m_impl->isShutdown) {
            return; // Don't send if shutting down
        }
    }

    // Build and send unsubscribe request with listen=false
    std::string requestJson = BuildJsonRpcRequest(gatewayRequestId, event, false);
    m_impl->transport->send(requestJson);
    // Note: We don't track the response for unsubscribe requests
    // The local listener has already been removed, so we're done
}

} // namespace core
} // namespace firebolt
