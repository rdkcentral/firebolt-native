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
#include <functional>
#include <string>
#include <cstdint>

#include <firebolt/common/FireboltSubscription.h>

namespace firebolt {
namespace common {

/**
 * @brief Wrapper for a FireboltSubscription that provides typed uint64_t event callbacks
 *
 * Wraps FireboltSubscription to provide type-safe event callbacks for unsigned 64-bit integer event data.
 * Internally parses JSON-RPC event payload and dispatches to typed callback.
 */
class UInt64Subscription {
public:
    explicit UInt64Subscription(FireboltSubscription subscription);
    ~UInt64Subscription();

    // Disable copy
    UInt64Subscription(const UInt64Subscription&) = delete;
    UInt64Subscription& operator=(const UInt64Subscription&) = delete;

    // Enable move
    UInt64Subscription(UInt64Subscription&&) noexcept = default;
    UInt64Subscription& operator=(UInt64Subscription&&) noexcept = default;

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

    /**
     * @brief Registers a callback for event notifications with typed uint64_t data
     * @param callback Function to call when event fires with uint64_t value and cancelled status
     *        Runs on an internal dispatcher thread, never on the transport thread.
     */
    void OnEvent(std::function<void(uint64_t, bool cancelled)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace common
} // namespace firebolt
