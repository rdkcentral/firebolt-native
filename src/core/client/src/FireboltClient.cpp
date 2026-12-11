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
#include "firebolt/common/Logging.h"
#include <nlohmann/json.hpp>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {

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
    : m_transport(transport)
    , m_nextRequestId(1)
    , m_eventRegistry(std::make_shared<EventRegistry>())
    , m_lifetimeState(std::make_shared<ClientLifetimeState>())
    , m_isShutdown(false) {

    // Register transport callback with lifetime-safe wrapper
    auto callbackWrapper = std::make_shared<MessageCallbackWrapper>(this, m_lifetimeState);
    m_transport->onMessageReceived([callbackWrapper](const std::string& message) {
        callbackWrapper->OnMessageReceived(message);
    });

    // Register connection status callback with lifetime-safe wrapper
    auto connectionCallbackWrapper = std::make_shared<ConnectionCallbackWrapper>(this, m_lifetimeState);
    m_transport->onConnectionStatusChanged([connectionCallbackWrapper](bool connected, const std::string& errorInfo) {
        connectionCallbackWrapper->OnConnectionStatusChanged(connected, errorInfo);
    });
}

FireboltClient::~FireboltClient() {
    shutdown();
}

void FireboltClient::shutdown() {
    // Invalidate lifetime state to prevent new callbacks
    if (m_lifetimeState) {
        m_lifetimeState->alive = false;
    }

    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_isShutdown = true;
    }

    // Disconnect the transport to stop receiving messages and unregister callbacks
    m_transport->disconnect();

    // Wait for in-flight callbacks to complete
    if (m_lifetimeState) {
        std::unique_lock<std::mutex> lock(m_lifetimeState->mutex);
        m_lifetimeState->cv.wait(lock, [this] {
            return m_lifetimeState->inflightCallbacks == 0;
        });
    }
}

void FireboltClient::OnConnectionStatusChanged(bool connected, const std::string& /* errorInfo */) {
    if (!connected) {
        // Connection lost - cancel all subscriptions and clear request ID mappings
        m_eventRegistry->CancelAll();
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_subscriptionMethods.clear();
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
                std::lock_guard<std::mutex> lock(m_mutex);

                // If we're shutting down, discard the message to avoid use-after-free
                if (m_isShutdown) {
                    return;
                }

                auto reqIt = m_pendingRequests.find(id);
                if (reqIt != m_pendingRequests.end()) {
                    operation = reqIt->second;
                    m_pendingRequests.erase(reqIt);
                }

                // Check if this is a subscription response
                auto subMethodIt = m_subscriptionMethods.find(id);
                if (subMethodIt != m_subscriptionMethods.end()) {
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
                uint64_t currentRequestId = m_eventRegistry->GetGatewayRequestId(eventToCancel);
                if (id == currentRequestId) {
                    m_eventRegistry->CancelSubscription(eventToCancel);
                }
                // Erase the mapping since we've processed this response
                {
                    std::lock_guard<std::mutex> lock(m_mutex);
                    m_subscriptionMethods.erase(id);
                }
            }
        }
        // Check if it's an ID-based event notification (has id, but no result/error)
        else if (json.contains("id") && !json.contains("result") && !json.contains("error")) {
            uint64_t id = json["id"];

            std::string event;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                auto subMethodIt = m_subscriptionMethods.find(id);
                if (subMethodIt != m_subscriptionMethods.end()) {
                    event = subMethodIt->second;
                }
            }

            // If we found the subscription, validate the ID and deliver the event
            if (!event.empty()) {
                // Validate that the request ID matches the current gateway request ID
                // This prevents delayed events from old subscriptions reaching new listeners
                uint64_t currentRequestId = m_eventRegistry->GetGatewayRequestId(event);
                if (id == currentRequestId) {
                    m_eventRegistry->DeliverEvent(event, message);
                }
                // If the ID doesn't match, this is a stale event from an old subscription
                // Do NOT fall through to method-based routing
            }
            // If no subscription found, check for method-based routing
            else if (json.contains("method") && json.contains("params")) {
                std::string method = json["method"];
                m_eventRegistry->DeliverEvent(method, message);
            }
        }
        // Check if it's a method-based notification (has method and params, no id)
        else if (json.contains("method") && json.contains("params")) {
            std::string method = json["method"];

            // Deliver event through EventRegistry
            m_eventRegistry->DeliverEvent(method, message);
        }
    } catch (const std::exception& e) {
        // Log error but don't crash
    }
}

std::string FireboltClient::BuildJsonRpcRequest(uint64_t requestId, const std::string& method, bool listen) {
    nlohmann::json request;
    request["jsonrpc"] = "2.0";
    request["id"] = requestId;
    request["method"] = method;

    // Build params with listen parameter
    nlohmann::json params;
    params["listen"] = listen;
    request["params"] = params;

    return request.dump();
}

void FireboltClient::SendUnsubscribeRequest(const std::string& event, uint64_t gatewayRequestId) {
    // Check if we're shutting down
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_isShutdown) {
            return; // Don't send if shutting down
        }
    }

    // Build and send unsubscribe request with listen=false
    std::string requestJson = BuildJsonRpcRequest(gatewayRequestId, event, false);
    m_transport->send(requestJson);
    // Note: We don't track the response for unsubscribe requests
    // The local listener has already been removed, so we're done
}

} // namespace core
} // namespace firebolt
