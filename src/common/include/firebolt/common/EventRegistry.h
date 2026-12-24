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

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace firebolt {
namespace common {

/**
 * @brief Handle for an individual event listener
 *
 * Stores the callback and metadata for a single listener on an event.
 * Uses shared_ptr for activity tracking to prevent use-after-free during concurrent removal.
 */
struct CallbackHandle {
    uint64_t handleId;
    std::function<void(const std::string&)> callback;
    std::shared_ptr<std::atomic<bool>> active;
    std::shared_ptr<std::atomic<int>> inflightDeliveries;
};

/**
 * @brief Thread-local callback tracking
 *
 * Tracks which callback is currently executing in each thread and its depth.
 * Used for safe self-unsubscription to distinguish this thread's deliveries from other threads'.
 */
struct ThreadCallbackInfo {
    std::string event;
    uint64_t handleId;
    int depth;  // Recursion depth for nested callbacks
};

/**
 * @brief Shared subscription state for an event
 *
 * Manages multiple listeners for a single event subscription.
 * Tracks whether the gateway has been notified and the gateway request ID.
 */
struct SharedSubscription {
    uint64_t listenerCount;
    std::vector<CallbackHandle> callbacks;
    bool gatewaySubscribed;
    uint64_t gatewayRequestId;
};

/**
 * @brief Registry for managing event subscriptions per client
 *
 * Provides multi-listener optimization by tracking listener counts
 * and managing gateway subscription state. Thread-safe for concurrent
 * access from transport and application threads.
 */
class EventRegistry {
public:
    EventRegistry();
    ~EventRegistry();

    // Disable copy
    EventRegistry(const EventRegistry&) = delete;
    EventRegistry& operator=(const EventRegistry&) = delete;

    // Enable move (out-of-line: Impl is incomplete here, and move-assign must
    // cancel this registry's registrations before taking over the source's)
    EventRegistry(EventRegistry&& other) noexcept;
    EventRegistry& operator=(EventRegistry&& other) noexcept;

    /**
     * @brief Adds a listener to an event
     * @param event Event name (e.g., "lifecycle2.onStateChanged")
     * @param callback Callback to invoke when event is received
     * @param requestId Request ID to use for the gateway call (allocated by client)
     * @param outHandleId Returns the handle ID for this listener
     * @param outGatewayRequestId Returns the request ID for gateway call (same as requestId)
     * @return true if gateway subscribe call is needed (first listener)
     */
    bool AddListener(const std::string& event,
                     std::function<void(const std::string&)> callback,
                     uint64_t requestId,
                     uint64_t& outHandleId,
                     uint64_t& outGatewayRequestId);

    /**
     * @brief Removes a listener from an event
     * @param event Event name
     * @param handleId Handle ID of the listener to remove
     * @param outGatewayRequestId Returns the request ID for gateway call
     * @return true if gateway unsubscribe call is needed (last listener)
     */
    bool RemoveListener(const std::string& event,
                       uint64_t handleId,
                       uint64_t& outGatewayRequestId);

    /**
     * @brief Delivers an event to all active listeners
     * @param event Event name
     * @param eventJson JSON string of the event payload
     */
    /**
     * @brief Delivers an event to all active listeners
     * @param event Event name
     * @param eventJson Serialized event payload
     * @param expectedGatewayRequestId When non-zero, delivery is skipped
     *        unless the subscription is still owned by this request. Makes
     *        the freshness check atomic with the listener snapshot so a
     *        delayed event cannot reach listeners of a re-registered
     *        subscription.
     */
    void DeliverEvent(const std::string& event, const std::string& eventJson,
                      uint64_t expectedGatewayRequestId = 0);

    /**
     * @brief Cancels a subscription and delivers cancelled=true to all listeners
     * @param event Event name
     * @param waitForDelivery When true, blocks until queued cancellation
     *        callbacks finish. Pass false on the transport-callback path:
     *        deliveries are self-owning and safe to outlive the caller, and
     *        waiting there can deadlock against shutdown()'s in-flight
     *        transport-callback barrier when a listener calls shutdown().
     * @param expectedGatewayRequestId When non-zero, the cancellation is
     *        skipped unless the subscription is still owned by this request.
     *        Guards stale send-failure rollbacks: a job from a previous
     *        connection must not cancel a subscription re-registered under a
     *        new request ID after reconnect. The check and the detach are
     *        atomic under the registry lock.
     */
    void CancelSubscription(const std::string& event, bool waitForDelivery = true,
                            uint64_t expectedGatewayRequestId = 0);

    /**
     * @brief Cancels all subscriptions and delivers cancelled=true to all listeners
     * @param waitForDelivery See CancelSubscription().
     */
    void CancelAll(bool waitForDelivery = true);

    /**
     * @brief Checks if a handle is still active in the registry
     * @param event Event name
     * @param handleId Handle ID to check
     * @return true if handle is active, false otherwise
     */
    bool IsHandleActive(const std::string& event, uint64_t handleId) const;

    /**
     * @brief Gets the current gateway request ID for an event
     * @param event Event name
     * @return Current gateway request ID, or 0 if event not found
     */
    uint64_t GetGatewayRequestId(const std::string& event) const;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace common
} // namespace firebolt
