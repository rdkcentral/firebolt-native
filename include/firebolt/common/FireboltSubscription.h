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

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include "FireboltResult.h"
#include "EventRegistry.h"

namespace firebolt {
namespace common {

/**
 * @brief Header-only wrapper for an active Firebolt event registration
 *
 * Represents a long-lived event registration. Manages subscription lifetime
 * and supports explicit unsubscription and automatic cleanup on destruction.
 */
class FireboltSubscription {
public:
    /**
     * @brief Callback type for sending unsubscribe request to gateway
     * @param event Event name to unsubscribe from
     * @param gatewayRequestId Request ID to use for the unsubscribe call
     */
    using UnsubscribeCallback = std::function<void(const std::string& event, uint64_t gatewayRequestId)>;

    FireboltSubscription(std::shared_ptr<EventRegistry> registry,
                        const std::string& event,
                        uint64_t handleId,
                        UnsubscribeCallback unsubscribeCallback = nullptr)
        : m_registry(registry)
        , m_event(event)
        , m_handleId(handleId)
        , m_unsubscribeCallback(std::move(unsubscribeCallback)) {
    }

    ~FireboltSubscription() {
        // Automatically unsubscribe on destruction
        Unsubscribe();
    }

    // Disable copy
    FireboltSubscription(const FireboltSubscription&) = delete;
    FireboltSubscription& operator=(const FireboltSubscription&) = delete;

    // Enable move
    FireboltSubscription(FireboltSubscription&& other) noexcept
        : m_registry(std::move(other.m_registry))
        , m_event(std::move(other.m_event))
        , m_handleId(other.m_handleId)
        , m_unsubscribeCallback(std::move(other.m_unsubscribeCallback)) {
        other.m_handleId = 0;
        other.m_unsubscribeCallback = nullptr;
    }

    FireboltSubscription& operator=(FireboltSubscription&& other) noexcept {
        if (this != &other) {
            Unsubscribe();
            m_registry = std::move(other.m_registry);
            m_event = std::move(other.m_event);
            m_handleId = other.m_handleId;
            m_unsubscribeCallback = std::move(other.m_unsubscribeCallback);
            other.m_handleId = 0;
            other.m_unsubscribeCallback = nullptr;
        }
        return *this;
    }

    /**
     * @brief Checks if the subscription is valid
     * @return true if valid, false if invalid
     */
    bool IsValid() const {
        return !m_registry.expired() && m_handleId != 0;
    }

    /**
     * @brief Checks if the subscription is active
     * @return true if active, false if unsubscribed or cancelled by platform
     */
    bool IsActive() const {
        if (!IsValid()) {
            return false;
        }
        auto registry = m_registry.lock();
        if (!registry) {
            return false;
        }
        return registry->IsHandleActive(m_event, m_handleId);
    }

    /**
     * @brief Unsubscribes from the event
     * @return true if unsubscription succeeded, false otherwise
     */
    bool Unsubscribe() {
        auto registry = m_registry.lock();
        if (registry && m_handleId != 0) {
            uint64_t gatewayRequestId;
            bool needsGatewayCall = registry->RemoveListener(m_event, m_handleId, gatewayRequestId);
            m_handleId = 0;

            // If this was the last listener, send the unsubscribe request to the gateway
            if (needsGatewayCall && m_unsubscribeCallback) {
                m_unsubscribeCallback(m_event, gatewayRequestId);
            }
            return true;
        }
        return false;
    }

private:
    std::weak_ptr<EventRegistry> m_registry;
    std::string m_event;
    uint64_t m_handleId;
    UnsubscribeCallback m_unsubscribeCallback;
};

} // namespace common
} // namespace firebolt
