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

#include <functional>
#include <string>
#include <cstdint>

namespace firebolt {
namespace common {

/**
 * @brief Callback type for sending unsubscribe request to gateway
 * @param event Event name to unsubscribe from
 * @param gatewayRequestId Request ID to use for the unsubscribe call
 */
using UnsubscribeCallback = std::function<void(const std::string& event, uint64_t gatewayRequestId)>;

/**
 * @brief Opaque interface for subscription state management
 *
 * This interface is implemented by the runtime library (libfirebolt-common.so)
 * and used by header-only wrappers (FireboltSubscription). It manages event
 * registration, lifecycle, callback dispatching, and cleanup.
 *
 * Responsibilities:
 * - Event registration and lifecycle management
 * - Event callback dispatching
 * - Subscription cancellation
 * - Subscription active state tracking
 * - Thread synchronization
 * - Transport interaction for unsubscribe
 */
class ISubscriptionState {
public:
    virtual ~ISubscriptionState() = default;

    /**
     * @brief Checks if the subscription is active
     * @return true if active, false if unsubscribed or cancelled by platform
     */
    virtual bool IsActive() const = 0;

    /**
     * @brief Unsubscribes from the event
     * @return true if unsubscription succeeded, false otherwise
     */
    virtual bool Unsubscribe() = 0;

    /**
     * @brief Gets the subscription handle ID
     * @return Handle ID
     */
    virtual uint64_t GetHandleId() const = 0;

    /**
     * @brief Gets the event name
     * @return Event name
     */
    virtual const std::string& GetEvent() const = 0;

    /**
     * @brief Adds a raw event handler to this subscription
     *
     * The handler is invoked with the raw JSON-RPC event message; an empty
     * message signals cancellation. Used by typed subscription wrappers to
     * connect OnEvent() callbacks to the registered dispatch path. Default is
     * a no-op for implementations that do not support additional handlers.
     */
    virtual void AddEventHandler(std::function<void(const std::string&)> /*handler*/) {}
};

} // namespace common
} // namespace firebolt
