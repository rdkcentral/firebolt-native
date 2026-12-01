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
#include <thread>
#include <chrono>

namespace firebolt {
namespace common {

EventRegistry::EventRegistry()
    : m_nextHandleId(1) {
}

EventRegistry::~EventRegistry() {
    CancelAll();
}

bool EventRegistry::AddListener(const std::string& event,
                                std::function<void(const std::string&)> callback,
                                uint64_t requestId,
                                uint64_t& outHandleId,
                                uint64_t& outGatewayRequestId) {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_subscriptions.find(event);
    if (it == m_subscriptions.end()) {
        // First listener for this event
        SharedSubscription subscription;
        subscription.listenerCount = 1;
        subscription.gatewaySubscribed = false;
        subscription.gatewayRequestId = requestId;
        auto active = std::make_shared<std::atomic<bool>>(true);
        auto inflight = std::make_shared<std::atomic<int>>(0);
        subscription.callbacks.push_back({m_nextHandleId++, std::move(callback), active, inflight});

        m_subscriptions[event] = subscription;

        outHandleId = m_nextHandleId - 1;
        outGatewayRequestId = subscription.gatewayRequestId;
        return true; // Gateway call needed
    } else {
        // Subsequent listener - just add to existing subscription
        SharedSubscription& subscription = it->second;
        subscription.listenerCount++;
        auto active = std::make_shared<std::atomic<bool>>(true);
        auto inflight = std::make_shared<std::atomic<int>>(0);
        subscription.callbacks.push_back({m_nextHandleId++, std::move(callback), active, inflight});

        outHandleId = m_nextHandleId - 1;
        outGatewayRequestId = subscription.gatewayRequestId;
        return false; // No gateway call needed
    }
}

bool EventRegistry::RemoveListener(const std::string& event,
                                   uint64_t handleId,
                                   uint64_t& outGatewayRequestId) {
    std::shared_ptr<std::atomic<bool>> activeToWait;
    std::shared_ptr<std::atomic<int>> inflightToWait;

    {
        std::lock_guard<std::mutex> lock(m_mutex);

        auto it = m_subscriptions.find(event);
        if (it == m_subscriptions.end()) {
            return false; // Event not found
        }

        SharedSubscription& subscription = it->second;

        // Find and deactivate the callback
        bool found = false;
        for (auto& callback : subscription.callbacks) {
            if (callback.handleId == handleId && *callback.active) {
                *callback.active = false;
                activeToWait = callback.active;
                inflightToWait = callback.inflightDeliveries;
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
        } else {
            // A local-only removal must not trigger a gateway unsubscribe.
            activeToWait.reset();
            // Clean up inactive callbacks periodically
            subscription.callbacks.erase(
                std::remove_if(subscription.callbacks.begin(), subscription.callbacks.end(),
                              [](const CallbackHandle& h) { return !*h.active; }),
                subscription.callbacks.end());
        }
    }

    // Wait for in-flight deliveries to complete before returning
    if (inflightToWait) {
        while (inflightToWait->load() > 0) {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    }

    return (activeToWait != nullptr);
}

void EventRegistry::DeliverEvent(const std::string& event, const std::string& eventJson) {
    std::vector<std::shared_ptr<std::atomic<bool>>> activeStates;
    std::vector<std::function<void(const std::string&)>> callbacks;
    std::vector<std::shared_ptr<std::atomic<int>>> inflightCounters;

    {
        std::lock_guard<std::mutex> lock(m_mutex);

        auto it = m_subscriptions.find(event);
        if (it == m_subscriptions.end()) {
            return; // No listeners for this event
        }

        // Copy callbacks and their shared state to deliver outside lock
        const SharedSubscription& subscription = it->second;
        for (const auto& callbackHandle : subscription.callbacks) {
            if (*callbackHandle.active) {
                activeStates.push_back(callbackHandle.active);
                callbacks.push_back(callbackHandle.callback);
                inflightCounters.push_back(callbackHandle.inflightDeliveries);
                (*callbackHandle.inflightDeliveries)++;
            }
        }
    }

    // Deliver to all active callbacks outside lock
    for (size_t i = 0; i < callbacks.size(); i++) {
        try {
            callbacks[i](eventJson);
        } catch (...) {
            // Log error but don't prevent other callbacks from receiving the event
        }
        (*inflightCounters[i])--;
    }
}

void EventRegistry::CancelSubscription(const std::string& event) {
    std::vector<std::shared_ptr<std::atomic<bool>>> activeStates;
    std::vector<std::function<void(const std::string&)>> callbacks;
    std::vector<std::shared_ptr<std::atomic<int>>> inflightCounters;

    {
        std::lock_guard<std::mutex> lock(m_mutex);

        auto it = m_subscriptions.find(event);
        if (it == m_subscriptions.end()) {
            return; // Event not found
        }

        // Deactivate and copy callbacks to deliver outside lock
        SharedSubscription& subscription = it->second;
        for (auto& callbackHandle : subscription.callbacks) {
            if (*callbackHandle.active) {
                *callbackHandle.active = false;
                activeStates.push_back(callbackHandle.active);
                callbacks.push_back(callbackHandle.callback);
                inflightCounters.push_back(callbackHandle.inflightDeliveries);
                (*callbackHandle.inflightDeliveries)++;
            }
        }

        // Remove the subscription
        m_subscriptions.erase(it);
    }

    // Deliver cancelled=true to all callbacks outside lock
    for (size_t i = 0; i < callbacks.size(); i++) {
        try {
            callbacks[i](""); // Empty JSON with cancelled=true indication
        } catch (...) {
            // Log error but don't prevent other callbacks
        }
        (*inflightCounters[i])--;
    }
}

void EventRegistry::CancelAll() {
    std::vector<std::shared_ptr<std::atomic<bool>>> activeStates;
    std::vector<std::function<void(const std::string&)>> callbacks;
    std::vector<std::shared_ptr<std::atomic<int>>> inflightCounters;

    {
        std::lock_guard<std::mutex> lock(m_mutex);

        // Collect and deactivate all callbacks
        for (auto& [event, subscription] : m_subscriptions) {
            for (auto& callbackHandle : subscription.callbacks) {
                if (*callbackHandle.active) {
                    *callbackHandle.active = false;
                    activeStates.push_back(callbackHandle.active);
                    callbacks.push_back(callbackHandle.callback);
                    inflightCounters.push_back(callbackHandle.inflightDeliveries);
                    (*callbackHandle.inflightDeliveries)++;
                }
            }
        }

        // Clear all subscriptions
        m_subscriptions.clear();
    }

    // Deliver cancelled=true to all callbacks outside lock
    for (size_t i = 0; i < callbacks.size(); i++) {
        try {
            callbacks[i](""); // Empty JSON with cancelled=true indication
        } catch (...) {
            // Log error but don't prevent other callbacks
        }
        (*inflightCounters[i])--;
    }
}

bool EventRegistry::IsHandleActive(const std::string& event, uint64_t handleId) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_subscriptions.find(event);
    if (it == m_subscriptions.end()) {
        return false; // Event not found
    }

    const SharedSubscription& subscription = it->second;
    for (const auto& callbackHandle : subscription.callbacks) {
        if (callbackHandle.handleId == handleId && *callbackHandle.active) {
            return true;
        }
    }

    return false;
}

} // namespace common
} // namespace firebolt
