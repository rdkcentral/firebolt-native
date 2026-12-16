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
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <memory>
#include <string>
#include "ISubscriptionState.h"

namespace firebolt {
namespace common {

/**
 * @brief Wrapper for an active Firebolt event registration
 *
 * Represents a long-lived event registration. Manages subscription lifetime
 * and supports explicit unsubscription and automatic cleanup on destruction.
 * Uses Pimpl pattern with ISubscriptionState for ABI stability.
 */
class FireboltSubscription {
public:
    /**
     * @brief Callback type for sending unsubscribe request to gateway
     * @param event Event name to unsubscribe from
     * @param gatewayRequestId Request ID to use for the unsubscribe call
     */
    using UnsubscribeCallback = std::function<void(const std::string& event, uint64_t gatewayRequestId)>;

    explicit FireboltSubscription(std::shared_ptr<ISubscriptionState> state);
    ~FireboltSubscription();

    // Disable copy
    FireboltSubscription(const FireboltSubscription&) = delete;
    FireboltSubscription& operator=(const FireboltSubscription&) = delete;

    // Enable move
    FireboltSubscription(FireboltSubscription&&) noexcept = default;
    FireboltSubscription& operator=(FireboltSubscription&&) noexcept = default;

    /**
     * @brief Checks if the subscription is valid
     * @return true if valid, false if invalid
     */
    bool IsValid() const;

    /**
     * @brief Checks if the subscription is active
     * @return true if active, false if unsubscribed or cancelled by platform
     */
    bool IsActive() const;

    /**
     * @brief Unsubscribes from the event
     * @return true if unsubscription succeeded, false otherwise
     */
    bool Unsubscribe();

private:
    std::shared_ptr<ISubscriptionState> m_state;
};

} // namespace common
} // namespace firebolt
