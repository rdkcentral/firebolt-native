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

#include "firebolt/secure/core/FireboltSecureClient.h"
#include "firebolt/secure/core/EnvelopeWrapper.h"
#include "firebolt/common/IOperationState.h"
#include "firebolt/common/EventRegistry.h"
#include <nlohmann/json.hpp>
#include <thread>
#include <chrono>

namespace firebolt {
namespace secure {
namespace core {

void SecureMessageCallbackWrapper::OnMessageReceived(const std::vector<uint8_t>& data) {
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
                    m_client->OnTransportMessage(data);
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

FireboltSecureClient::FireboltSecureClient(std::shared_ptr<IFireboltBufferTransport> transport)
    : m_transport(transport)
    , m_nextRequestId(1)
    , m_eventRegistry(std::make_shared<EventRegistry>())
    , m_lifetimeState(std::make_shared<SecureClientLifetimeState>())
    , m_isShutdown(false) {

    // Register transport callback with lifetime-safe wrapper
    auto callbackWrapper = std::make_shared<SecureMessageCallbackWrapper>(this, m_lifetimeState);
    m_transport->onMessageReceived([callbackWrapper](const std::vector<uint8_t>& data) {
        callbackWrapper->OnMessageReceived(data);
    });
}

FireboltSecureClient::~FireboltSecureClient() {
    shutdown();
}

void FireboltSecureClient::shutdown() {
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

void FireboltSecureClient::OnTransportMessage(const std::vector<uint8_t>& data) {
    uint64_t requestId = 0;
    std::string jsonRpc;
    if (!EnvelopeWrapper::UnwrapResponse(data, requestId, jsonRpc)) {
        return;
    }

    try {
        auto json = nlohmann::json::parse(jsonRpc);

        // Check if it's a response (has id and result/error)
        if (json.contains("id")) {
            std::shared_ptr<IOperationState> operation;
            std::string eventToCancel;
            bool isSubscriptionAck = false;

            {
                std::lock_guard<std::mutex> lock(m_mutex);

                // If we're shutting down, discard the message to avoid use-after-free
                if (m_isShutdown) {
                    return;
                }

                auto reqIt = m_pendingRequests.find(requestId);
                if (reqIt != m_pendingRequests.end()) {
                    operation = reqIt->second;
                    m_pendingRequests.erase(reqIt);
                }

                // Check if this is a subscription response
                auto subMethodIt = m_subscriptionMethods.find(requestId);
                if (subMethodIt != m_subscriptionMethods.end()) {
                    eventToCancel = subMethodIt->second;
                    isSubscriptionAck = true;
                    // Don't erase the mapping - keep it for ID-based event notifications
                }
            }

            if (operation) {
                operation->Complete(jsonRpc);
            }

            // Cancel subscription if this was a subscription ACK with an error
            // Do this after releasing the lock to avoid deadlock
            if (isSubscriptionAck && !eventToCancel.empty() && json.contains("error")) {
                // Only cancel if the response ID matches the current gateway request ID
                // This prevents delayed error responses from cancelled subscriptions affecting new listeners
                uint64_t currentRequestId = m_eventRegistry->GetGatewayRequestId(eventToCancel);
                if (requestId == currentRequestId) {
                    m_eventRegistry->CancelSubscription(eventToCancel);
                }
                // Erase the mapping since we've processed this response
                {
                    std::lock_guard<std::mutex> lock(m_mutex);
                    m_subscriptionMethods.erase(requestId);
                }
            }
        }
        // Check if it's an ID-based event notification (has no result/error)
        else {
            std::string event;

            {
                std::lock_guard<std::mutex> lock(m_mutex);
                auto subMethodIt = m_subscriptionMethods.find(requestId);
                if (subMethodIt != m_subscriptionMethods.end()) {
                    event = subMethodIt->second;
                }
            }

            // If we found the subscription, deliver the event
            if (!event.empty()) {
                m_eventRegistry->DeliverEvent(event, jsonRpc);
            }
            // If it has a method field, also deliver via method-based routing for compatibility
            else if (json.contains("method") && json.contains("params")) {
                std::string method = json["method"];
                m_eventRegistry->DeliverEvent(method, jsonRpc);
            }
        }
    } catch (const std::exception& e) {
        // Log error but don't crash
    }
}
        // Check if it's an ID-based notification (has id, method, and params, but no result/error)
        // Some gateways send events with the subscription ID
        else if (json.contains("id") && json.contains("method") && json.contains("params") && !json.contains("result") && !json.contains("error")) {
            std::string event;

            {
                std::lock_guard<std::mutex> lock(m_mutex);
                auto subMethodIt = m_subscriptionMethods.find(requestId);
                if (subMethodIt != m_subscriptionMethods.end()) {
                    event = subMethodIt->second;
                }
            }

            // If we found the subscription, deliver the event
            if (!event.empty()) {
                m_eventRegistry->DeliverEvent(event, jsonRpc);
            }
        }
        // Check if it's a notification (has method and params, no id)
        else if (json.contains("method") && json.contains("params")) {
            std::string method = json["method"];

            // Deliver event through EventRegistry
            m_eventRegistry->DeliverEvent(method, jsonRpc);
        }
    } catch (const std::exception& e) {
        // Log error but don't crash
    }
}

std::vector<uint8_t> FireboltSecureClient::BuildRequest(uint64_t requestId, const std::string& method, const std::string& paramsJson) {
    return EnvelopeWrapper::WrapRequest(requestId, method, paramsJson);
}

void FireboltSecureClient::SendUnsubscribeRequest(const std::string& event, uint64_t gatewayRequestId) {
    // Check if we're shutting down
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_isShutdown) {
            return; // Don't send if shutting down
        }
    }

    // Send the Firebolt unsubscribe parameters inside the Protobuf envelope.
    m_transport->send(BuildRequest(gatewayRequestId, event, R"({"listen":false})"));
    // Note: We don't track the response for unsubscribe requests
    // The local listener has already been removed, so we're done
}

} // namespace core
} // namespace secure
} // namespace firebolt
