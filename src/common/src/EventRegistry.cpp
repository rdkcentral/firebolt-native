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

// Thread-local tracking of currently executing callbacks
// Maps event+handleId to indicate which callback is running in this thread
thread_local std::pair<std::string, uint64_t> s_currentCallback = {"", 0};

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
    bool isCurrentThreadCallback = false;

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

                // Check if this is the callback currently executing in this thread
                if (s_currentCallback.first == event && s_currentCallback.second == handleId) {
                    isCurrentThreadCallback = true;
                }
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
    // Skip waiting if this is the callback currently executing in this thread (self-removal)
    if (inflightToWait && !isCurrentThreadCallback) {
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
    std::vector<uint64_t> handleIds;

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
                handleIds.push_back(callbackHandle.handleId);
            }
        }
    }

    // Deliver to all active callbacks outside lock
    for (size_t i = 0; i < callbacks.size(); i++) {
        // Mark this callback as executing in this thread
        s_currentCallback = {event, handleIds[i]};
        (*inflightCounters[i])++;

        try {
            callbacks[i](eventJson);
        } catch (...) {
            // Log error but don't prevent other callbacks from receiving the event
        }

        (*inflightCounters[i])--;
        s_currentCallback = {"", 0}; // Clear thread-local tracking
    }
}

void EventRegistry::CancelSubscription(const std::string& event) {
    std::vector<std::shared_ptr<std::atomic<bool>>> activeStates;
    std::vector<std::function<void(const std::string&)>> callbacks;
    std::vector<std::shared_ptr<std::atomic<int>>> inflightCounters;
    std::vector<uint64_t> handleIds;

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
                handleIds.push_back(callbackHandle.handleId);
            }
        }

        // Don't erase immediately - wait for callbacks to complete first
        // This prevents use-after-free if concurrent Unsubscribe() returns early
    }

    // Deliver cancelled=true to all callbacks outside lock
    for (size_t i = 0; i < callbacks.size(); i++) {
        s_currentCallback = {event, handleIds[i]};
        (*inflightCounters[i])++;

        try {
            callbacks[i](""); // Empty JSON with cancelled=true indication
        } catch (...) {
            // Log error but don't prevent other callbacks
        }

        (*inflightCounters[i])--;
        s_currentCallback = {"", 0};
    }

    // Wait for all in-flight callbacks to complete
    for (size_t i = 0; i < inflightCounters.size(); i++) {
        while (inflightCounters[i]->load() > 0) {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    }

    // Now it's safe to erase the subscription
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_subscriptions.erase(event);
    }
}

void EventRegistry::CancelAll() {
    std::vector<std::shared_ptr<std::atomic<bool>>> activeStates;
    std::vector<std::function<void(const std::string&)>> callbacks;
    std::vector<std::shared_ptr<std::atomic<int>>> inflightCounters;
    std::vector<std::string> events;
    std::vector<uint64_t> handleIds;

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
                    events.push_back(event);
                    handleIds.push_back(callbackHandle.handleId);
                }
            }
        }

        // Don't clear immediately - wait for callbacks to complete first
    }

    // Deliver cancelled=true to all callbacks outside lock
    for (size_t i = 0; i < callbacks.size(); i++) {
        s_currentCallback = {events[i], handleIds[i]};
        (*inflightCounters[i])++;

        try {
            callbacks[i](""); // Empty JSON with cancelled=true indication
        } catch (...) {
            // Log error but don't prevent other callbacks
        }

        (*inflightCounters[i])--;
        s_currentCallback = {"", 0};
    }

    // Wait for all in-flight callbacks to complete
    for (size_t i = 0; i < inflightCounters.size(); i++) {
        while (inflightCounters[i]->load() > 0) {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    }

    // Now it's safe to clear all subscriptions
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_subscriptions.clear();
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

uint64_t EventRegistry::GetGatewayRequestId(const std::string& event) const {
    std::lock_guard<std::mutex> lock(m_mutex);

    auto it = m_subscriptions.find(event);
    if (it == m_subscriptions.end()) {
        return 0; // Event not found
    }

    return it->second.gatewayRequestId;
}

} // namespace common
} // namespace firebolt
