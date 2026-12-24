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
#include "CallbackDispatcher.h"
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

EventRegistry::EventRegistry(EventRegistry&& other) noexcept
    : m_impl(std::move(other.m_impl)) {
}

EventRegistry& EventRegistry::operator=(EventRegistry&& other) noexcept {
    if (this != &other) {
        // Cancel this registry's registrations before replacing them; the
        // moved-from source is left with a null Impl that is safe to destroy.
        CancelAll();
        m_impl = std::move(other.m_impl);
    }
    return *this;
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

namespace {

// Runs a user event callback off the calling (transport) thread on the shared
// dispatcher, with the thread-local tracking used for self-unsubscribe depth
// and the in-flight delivery counter maintained around the invocation.
// When pendingWork is provided it is incremented before posting and
// decremented when the task finishes, so callers can wait for work that is
// still queued on the dispatcher rather than only for executing callbacks.
void DeliverCallback(const std::string& event,
                     uint64_t handleId,
                     const std::function<void(const std::string&)>& callback,
                     const std::string& payload,
                     std::shared_ptr<std::atomic<bool>> active,
                     std::shared_ptr<std::atomic<int>> inflight,
                     bool requireActive,
                     std::shared_ptr<std::atomic<int>> pendingWork = nullptr) {
    if (pendingWork) {
        (*pendingWork)++;
    }
    firebolt::common::detail::CallbackDispatcher::instance().postOrRun(
        [event, handleId, callback, payload, active, inflight, requireActive, pendingWork]() mutable {
            (*inflight)++;
            if (!requireActive || *active) {
                ThreadCallbackInfo prev = s_currentCallback;
                s_currentCallback = {event, handleId, prev.depth + 1};
                try {
                    callback(payload);
                } catch (...) {
                    // Log error but don't prevent other callbacks
                }
                s_currentCallback = prev;
            }
            (*inflight)--;
            if (pendingWork) {
                (*pendingWork)--;
            }
        });
}

} // namespace

void EventRegistry::DeliverEvent(const std::string& event, const std::string& eventJson,
                                 uint64_t expectedGatewayRequestId) {
    // Snapshot active callback handles under the lock, then deliver each on
    // the dispatcher thread. The per-handle active flag is rechecked inside
    // the task so a listener removed between snapshot and delivery is skipped.
    struct Delivery {
        std::function<void(const std::string&)> callback;
        uint64_t handleId;
        std::shared_ptr<std::atomic<bool>> active;
        std::shared_ptr<std::atomic<int>> inflight;
    };
    std::vector<Delivery> deliveries;

    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);

        auto it = m_impl->subscriptions.find(event);
        if (it == m_impl->subscriptions.end()) {
            return; // No listeners for this event
        }

        // Stale event guard: only deliver while the subscription is still
        // owned by the expected gateway request (see CancelSubscription).
        if (expectedGatewayRequestId != 0 &&
            it->second.gatewayRequestId != expectedGatewayRequestId) {
            return;
        }

        for (auto& callbackHandle : it->second.callbacks) {
            if (*callbackHandle.active) {
                deliveries.push_back({callbackHandle.callback,
                                      callbackHandle.handleId,
                                      callbackHandle.active,
                                      callbackHandle.inflightDeliveries});
            }
        }
    }

    for (auto& delivery : deliveries) {
        DeliverCallback(event, delivery.handleId, delivery.callback, eventJson,
                        delivery.active, delivery.inflight, true);
    }
}

void EventRegistry::CancelSubscription(const std::string& event, bool waitForDelivery,
                                       uint64_t expectedGatewayRequestId) {
    struct CancelDelivery {
        std::function<void(const std::string&)> callback;
        std::shared_ptr<std::atomic<int>> inflight;
        uint64_t handleId;
    };
    std::vector<CancelDelivery> deliveries;

    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);

        auto it = m_impl->subscriptions.find(event);
        if (it == m_impl->subscriptions.end()) {
            return; // Event not found
        }

        // Stale rollback guard: only cancel when the subscription is still
        // owned by the expected gateway request. A send job from a previous
        // connection must not tear down a subscription re-registered under a
        // new request ID after reconnect.
        if (expectedGatewayRequestId != 0 &&
            it->second.gatewayRequestId != expectedGatewayRequestId) {
            return;
        }

        // Detach the subscription from the registry before invoking callbacks
        // This prevents new listeners from joining this subscription during cancellation
        SharedSubscription cancelledSubscription = std::move(it->second);
        m_impl->subscriptions.erase(it);

        // Deactivate all callbacks in the detached subscription
        for (auto& callbackHandle : cancelledSubscription.callbacks) {
            if (*callbackHandle.active) {
                *callbackHandle.active = false;
                deliveries.push_back({callbackHandle.callback,
                                      callbackHandle.inflightDeliveries,
                                      callbackHandle.handleId});
            }
        }
    }

    // Deliver cancelled=true to all callbacks on the dispatcher thread.
    // pendingWork is counted before posting so a waiting caller cannot return
    // while cancellation callbacks are still queued; when invoked on the
    // dispatcher thread itself, postOrRun executes them inline and the count
    // is already zero, so the barrier cannot deadlock. Callers on the
    // transport-callback path pass waitForDelivery=false: the posted tasks
    // are fully self-owning, and blocking here can deadlock against
    // shutdown()'s in-flight transport-callback barrier.
    auto pendingWork = std::make_shared<std::atomic<int>>(0);
    for (auto& delivery : deliveries) {
        DeliverCallback(event, delivery.handleId, delivery.callback, "",
                        nullptr, delivery.inflight, false, pendingWork);
    }

    if (!waitForDelivery) {
        return;
    }

    // Wait for all queued and in-flight cancellation callbacks to complete
    while (pendingWork->load() > 0) {
        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
}

void EventRegistry::CancelAll(bool waitForDelivery) {
    // A moved-from registry has no Impl; destruction must be a safe no-op.
    if (!m_impl) {
        return;
    }

    struct CancelDelivery {
        std::function<void(const std::string&)> callback;
        std::shared_ptr<std::atomic<int>> inflight;
        uint64_t handleId;
    };
    std::vector<CancelDelivery> deliveries;

    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);

        // Detach all subscriptions from the registry before invoking callbacks
        // This prevents new listeners from joining during cancellation
        std::vector<SharedSubscription> cancelledSubscriptions;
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
                    deliveries.push_back({callbackHandle.callback,
                                          callbackHandle.inflightDeliveries,
                                          callbackHandle.handleId});
                }
            }
        }
    }

    // Deliver cancelled=true to all callbacks on the dispatcher thread.
    // pendingWork is counted before posting so a waiting caller cannot return
    // while cancellation callbacks are still queued; when invoked on the
    // dispatcher thread itself, postOrRun executes them inline and the count
    // is already zero, so the barrier cannot deadlock. Callers on the
    // transport-callback path pass waitForDelivery=false: the posted tasks
    // are fully self-owning, and blocking here can deadlock against
    // shutdown()'s in-flight transport-callback barrier.
    auto pendingWork = std::make_shared<std::atomic<int>>(0);
    for (auto& delivery : deliveries) {
        DeliverCallback("", delivery.handleId, delivery.callback, "",
                        nullptr, delivery.inflight, false, pendingWork);
    }

    if (!waitForDelivery) {
        return;
    }

    // Wait for all queued and in-flight cancellation callbacks to complete
    while (pendingWork->load() > 0) {
        std::this_thread::sleep_for(std::chrono::microseconds(100));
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
