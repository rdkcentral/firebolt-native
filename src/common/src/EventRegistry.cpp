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
#include <unordered_map>
#include <mutex>
#include <atomic>

namespace firebolt {
namespace common {

// Thread-local tracking of currently executing callbacks
// Tracks event, handleId, and recursion depth for safe self-unsubscription
thread_local ThreadCallbackInfo s_currentCallback = {"", 0, 0};

struct EventRegistry::Impl {
    mutable std::mutex mutex;
    std::unordered_map<std::string, SharedSubscription> subscriptions;
    uint64_t nextHandleId;

    Impl() : nextHandleId(1) {}
};

EventRegistry::EventRegistry()
    : m_impl(std::make_unique<Impl>()) {
}

EventRegistry::~EventRegistry() {
    CancelAll();
}

bool EventRegistry::AddListener(const std::string& event,
                                std::function<void(const std::string&)> callback,
                                uint64_t requestId,
                                uint64_t& outHandleId,
                                uint64_t& outGatewayRequestId) {
    std::lock_guard<std::mutex> lock(m_impl->mutex);

    auto it = m_impl->subscriptions.find(event);
    if (it == m_impl->subscriptions.end()) {
        // First listener for this event
        SharedSubscription subscription;
        subscription.listenerCount = 1;
        subscription.gatewaySubscribed = false;
        subscription.gatewayRequestId = requestId;
        auto active = std::make_shared<std::atomic<bool>>(true);
        auto inflight = std::make_shared<std::atomic<int>>(0);
        subscription.callbacks.push_back({m_impl->nextHandleId++, std::move(callback), active, inflight});

        m_impl->subscriptions[event] = subscription;

        outHandleId = m_impl->nextHandleId - 1;
        outGatewayRequestId = subscription.gatewayRequestId;
        return true; // Gateway call needed
    } else {
        // Subsequent listener - just add to existing subscription
        SharedSubscription& subscription = it->second;
        subscription.listenerCount++;
        auto active = std::make_shared<std::atomic<bool>>(true);
        auto inflight = std::make_shared<std::atomic<int>>(0);
        subscription.callbacks.push_back({m_impl->nextHandleId++, std::move(callback), active, inflight});

        outHandleId = m_impl->nextHandleId - 1;
        outGatewayRequestId = subscription.gatewayRequestId;
        return false; // No gateway call needed
    }
}

bool EventRegistry::RemoveListener(const std::string& event,
                                   uint64_t handleId,
                                   uint64_t& outGatewayRequestId) {
    std::shared_ptr<std::atomic<bool>> activeToWait;
    std::shared_ptr<std::atomic<int>> inflightToWait;
    int currentDepth = 0;

    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);

        auto it = m_impl->subscriptions.find(event);
        if (it == m_impl->subscriptions.end()) {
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
                if (s_currentCallback.event == event && s_currentCallback.handleId == handleId) {
                    currentDepth = s_currentCallback.depth;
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
            m_impl->subscriptions.erase(it);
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
    // If this is the callback currently executing in this thread, wait only for other threads' deliveries
    // by subtracting this thread's recursion depth from the count
    if (inflightToWait) {
        int targetCount = currentDepth;  // Allow this thread's nested callbacks to complete
        while (inflightToWait->load() > targetCount) {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    }

    return (activeToWait != nullptr);
}

void EventRegistry::DeliverEvent(const std::string& event, const std::string& eventJson) {
    // Snapshot callback handles first, then deliver each with immediate counter increment
    // This prevents deadlocks when one listener unsubscribes another
    std::vector<std::pair<std::function<void(const std::string&)>, uint64_t>> callbackSnapshot;
    
    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);

        auto it = m_impl->subscriptions.find(event);
        if (it == m_impl->subscriptions.end()) {
            return; // No listeners for this event
        }

        SharedSubscription& subscription = it->second;

        // Snapshot all active callback handles (their identities)
        for (auto& callbackHandle : subscription.callbacks) {
            if (*callbackHandle.active) {
                callbackSnapshot.push_back({callbackHandle.callback, callbackHandle.handleId});
            }
        }
    }

    // Deliver each callback with immediate counter increment
    for (auto& [callback, handleId] : callbackSnapshot) {
        std::shared_ptr<std::atomic<int>> inflightCounter;
        bool shouldDeliver = false;

        // Recheck activity and increment counter under mutex immediately before delivery
        {
            std::lock_guard<std::mutex> lock(m_impl->mutex);

            auto it = m_impl->subscriptions.find(event);
            if (it == m_impl->subscriptions.end()) {
                continue; // Event was removed
            }

            SharedSubscription& subscription = it->second;

            // Find the callback by handleId and recheck activity
            for (auto& callbackHandle : subscription.callbacks) {
                if (callbackHandle.handleId == handleId && *callbackHandle.active) {
                    inflightCounter = callbackHandle.inflightDeliveries;
                    (*inflightCounter)++;
                    shouldDeliver = true;
                    break;
                }
            }
        }

        if (!shouldDeliver) {
            continue; // Callback was deactivated or removed
        }

        // Deliver the callback outside lock
        s_currentCallback = {event, handleId, s_currentCallback.depth + 1};

        try {
            callback(eventJson);
        } catch (...) {
            // Log error but don't prevent other callbacks from receiving the event
        }

        s_currentCallback.depth--;

        // Decrement in-flight count after callback completes
        if (inflightCounter) {
            (*inflightCounter)--;
        }
    }
}

void EventRegistry::CancelSubscription(const std::string& event) {
    std::vector<std::shared_ptr<std::atomic<bool>>> activeStates;
    std::vector<std::function<void(const std::string&)>> callbacks;
    std::vector<std::shared_ptr<std::atomic<int>>> inflightCounters;
    std::vector<uint64_t> handleIds;
    SharedSubscription cancelledSubscription;

    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);

        auto it = m_impl->subscriptions.find(event);
        if (it == m_impl->subscriptions.end()) {
            return; // Event not found
        }

        // Detach the subscription from the registry before invoking callbacks
        // This prevents new listeners from joining this subscription during cancellation
        cancelledSubscription = std::move(it->second);
        m_impl->subscriptions.erase(it);

        // Deactivate all callbacks in the detached subscription
        for (auto& callbackHandle : cancelledSubscription.callbacks) {
            if (*callbackHandle.active) {
                *callbackHandle.active = false;
                activeStates.push_back(callbackHandle.active);
                callbacks.push_back(callbackHandle.callback);
                inflightCounters.push_back(callbackHandle.inflightDeliveries);
                handleIds.push_back(callbackHandle.handleId);
            }
        }
    }

    // Deliver cancelled=true to all callbacks outside lock
    for (size_t i = 0; i < callbacks.size(); i++) {
        s_currentCallback = {event, handleIds[i], s_currentCallback.depth + 1};
        (*inflightCounters[i])++;

        try {
            callbacks[i](""); // Empty JSON with cancelled=true indication
        } catch (...) {
            // Log error but don't prevent other callbacks
        }

        (*inflightCounters[i])--;
        s_currentCallback.depth--;
    }

    // Wait for all in-flight callbacks to complete
    for (size_t i = 0; i < inflightCounters.size(); i++) {
        while (inflightCounters[i]->load() > 0) {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    }
}

void EventRegistry::CancelAll() {
    std::vector<std::shared_ptr<std::atomic<bool>>> activeStates;
    std::vector<std::function<void(const std::string&)>> callbacks;
    std::vector<std::shared_ptr<std::atomic<int>>> inflightCounters;
    std::vector<std::string> events;
    std::vector<uint64_t> handleIds;
    std::vector<SharedSubscription> cancelledSubscriptions;

    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);

        // Detach all subscriptions from the registry before invoking callbacks
        // This prevents new listeners from joining during cancellation
        cancelledSubscriptions.reserve(m_impl->subscriptions.size());
        for (auto& [event, subscription] : m_impl->subscriptions) {
            cancelledSubscriptions.push_back(std::move(subscription));
        }
        m_impl->subscriptions.clear();

        // Collect and deactivate all callbacks from detached subscriptions
        for (auto& subscription : cancelledSubscriptions) {
            for (auto& callbackHandle : subscription.callbacks) {
                if (*callbackHandle.active) {
                    *callbackHandle.active = false;
                    activeStates.push_back(callbackHandle.active);
                    callbacks.push_back(callbackHandle.callback);
                    inflightCounters.push_back(callbackHandle.inflightDeliveries);
                    events.push_back("");  // Event name not needed for CancelAll
                    handleIds.push_back(callbackHandle.handleId);
                }
            }
        }
    }

    // Deliver cancelled=true to all callbacks outside lock
    for (size_t i = 0; i < callbacks.size(); i++) {
        s_currentCallback = {events[i], handleIds[i], s_currentCallback.depth + 1};
        (*inflightCounters[i])++;

        try {
            callbacks[i](""); // Empty JSON with cancelled=true indication
        } catch (...) {
            // Log error but don't prevent other callbacks
        }

        (*inflightCounters[i])--;
        s_currentCallback.depth--;
    }

    // Wait for all in-flight callbacks to complete
    for (size_t i = 0; i < inflightCounters.size(); i++) {
        while (inflightCounters[i]->load() > 0) {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    }
}

bool EventRegistry::IsHandleActive(const std::string& event, uint64_t handleId) const {
    std::lock_guard<std::mutex> lock(m_impl->mutex);

    auto it = m_impl->subscriptions.find(event);
    if (it == m_impl->subscriptions.end()) {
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
    std::lock_guard<std::mutex> lock(m_impl->mutex);

    auto it = m_impl->subscriptions.find(event);
    if (it == m_impl->subscriptions.end()) {
        return 0; // Event not found
    }

    return it->second.gatewayRequestId;
}

} // namespace common
} // namespace firebolt
