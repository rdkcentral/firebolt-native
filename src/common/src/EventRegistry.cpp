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

#include "firebolt/common/EventRegistry.h"

namespace firebolt {
namespace common {

EventRegistry::EventRegistry()
    : m_nextHandleId(1)
    , m_nextRequestId(1) {
}

EventRegistry::~EventRegistry() {
    CancelAll();
}

bool EventRegistry::AddListener(const std::string& event,
                                std::function<void(const std::string&)> callback,
                                uint64_t& outHandleId,
                                uint64_t& outGatewayRequestId) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_subscriptions.find(event);
    if (it == m_subscriptions.end()) {
        // First listener for this event
        SharedSubscription subscription;
        subscription.listenerCount = 1;
        subscription.gatewaySubscribed = false;
        subscription.gatewayRequestId = m_nextRequestId++;
        subscription.callbacks.push_back({m_nextHandleId++, std::move(callback), true});

        m_subscriptions[event] = subscription;

        outHandleId = m_nextHandleId - 1;
        outGatewayRequestId = subscription.gatewayRequestId;
        return true; // Gateway call needed
    } else {
        // Subsequent listener - just add to existing subscription
        SharedSubscription& subscription = it->second;
        subscription.listenerCount++;
        subscription.callbacks.push_back({m_nextHandleId++, std::move(callback), true});

        outHandleId = m_nextHandleId - 1;
        outGatewayRequestId = subscription.gatewayRequestId;
        return false; // No gateway call needed
    }
}

bool EventRegistry::RemoveListener(const std::string& event,
                                   uint64_t handleId,
                                   uint64_t& outGatewayRequestId) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_subscriptions.find(event);
    if (it == m_subscriptions.end()) {
        return false; // Event not found
    }

    SharedSubscription& subscription = it->second;

    // Find and remove the callback
    bool found = false;
    for (auto& callback : subscription.callbacks) {
        if (callback.handleId == handleId && callback.active) {
            callback.active = false;
            found = true;
            break;
        }
    }

    if (!found) {
        return false; // Handle not found
    }

    subscription.listenerCount--;

    // If this was the last listener, remove the subscription
    if (subscription.listenerCount == 0) {
        outGatewayRequestId = subscription.gatewayRequestId;
        m_subscriptions.erase(it);
        return true; // Gateway unsubscribe call needed
    } else {
        // Clean up inactive callbacks periodically
        subscription.callbacks.erase(
            std::remove_if(subscription.callbacks.begin(), subscription.callbacks.end(),
                          [](const CallbackHandle& h) { return !h.active; }),
            subscription.callbacks.end());

        return false; // No gateway call needed
    }
}

void EventRegistry::DeliverEvent(const std::string& event, const std::string& eventJson) {
    std::vector<CallbackHandle> callbacksCopy;

    {
        std::lock_guard<std::mutex> lock(m_mutex);

        auto it = m_subscriptions.find(event);
        if (it == m_subscriptions.end()) {
            return; // No listeners for this event
        }

        // Copy callbacks to deliver outside lock
        const SharedSubscription& subscription = it->second;
        for (const auto& callback : subscription.callbacks) {
            if (callback.active) {
                callbacksCopy.push_back(callback);
            }
        }
    }

    // Deliver to all active callbacks outside lock
    for (const auto& callback : callbacksCopy) {
        try {
            callback.callback(eventJson);
        } catch (...) {
            // Log error but don't prevent other callbacks from receiving the event
        }
    }
}

void EventRegistry::CancelSubscription(const std::string& event) {
    std::vector<CallbackHandle> callbacksCopy;

    {
        std::lock_guard<std::mutex> lock(m_mutex);

        auto it = m_subscriptions.find(event);
        if (it == m_subscriptions.end()) {
            return; // Event not found
        }

        // Copy callbacks to deliver outside lock
        SharedSubscription& subscription = it->second;
        for (auto& callback : subscription.callbacks) {
            if (callback.active) {
                callback.active = false;
                callbacksCopy.push_back(callback);
            }
        }

        // Remove the subscription
        m_subscriptions.erase(it);
    }

    // Deliver cancelled=true to all callbacks outside lock
    for (const auto& callback : callbacksCopy) {
        try {
            callback.callback(""); // Empty JSON with cancelled=true indication
        } catch (...) {
            // Log error but don't prevent other callbacks
        }
    }
}

void EventRegistry::CancelAll() {
    std::vector<std::vector<CallbackHandle>> allCallbacks;

    {
        std::lock_guard<std::mutex> lock(m_mutex);

        // Collect all callbacks
        for (auto& [event, subscription] : m_subscriptions) {
            std::vector<CallbackHandle> callbacksCopy;
            for (auto& callback : subscription.callbacks) {
                if (callback.active) {
                    callback.active = false;
                    callbacksCopy.push_back(callback);
                }
            }
            allCallbacks.push_back(std::move(callbacksCopy));
        }

        // Clear all subscriptions
        m_subscriptions.clear();
    }

    // Deliver cancelled=true to all callbacks outside lock
    for (const auto& callbacks : allCallbacks) {
        for (const auto& callback : callbacks) {
            try {
                callback.callback(""); // Empty JSON with cancelled=true indication
            } catch (...) {
                // Log error but don't prevent other callbacks
            }
        }
    }
}

} // namespace common
} // namespace firebolt
