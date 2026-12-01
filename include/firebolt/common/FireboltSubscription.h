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

#include <cstdint>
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
    FireboltSubscription(EventRegistry* registry, const std::string& event, uint64_t handleId)
        : m_registry(registry)
        , m_event(event)
        , m_handleId(handleId) {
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
        : m_registry(other.m_registry)
        , m_event(std::move(other.m_event))
        , m_handleId(other.m_handleId) {
        other.m_registry = nullptr;
        other.m_handleId = 0;
    }

    FireboltSubscription& operator=(FireboltSubscription&& other) noexcept {
        if (this != &other) {
            Unsubscribe();
            m_registry = other.m_registry;
            m_event = std::move(other.m_event);
            m_handleId = other.m_handleId;
            other.m_registry = nullptr;
            other.m_handleId = 0;
        }
        return *this;
    }

    /**
     * @brief Checks if the subscription is valid
     * @return true if valid, false if invalid
     */
    bool IsValid() const {
        return m_registry != nullptr && m_handleId != 0;
    }

    /**
     * @brief Checks if the subscription is active
     * @return true if active, false if unsubscribed
     */
    bool IsActive() const {
        // For now, assume active if valid (EventRegistry doesn't expose IsActive per-handle)
        return IsValid();
    }

    /**
     * @brief Unsubscribes from the event
     * @return true if unsubscription succeeded, false otherwise
     */
    bool Unsubscribe() {
        if (m_registry && m_handleId != 0) {
            uint64_t gatewayRequestId;
            m_registry->RemoveListener(m_event, m_handleId, gatewayRequestId);
            m_handleId = 0;
            return true;
        }
        return false;
    }

private:
    EventRegistry* m_registry;
    std::string m_event;
    uint64_t m_handleId;
};

} // namespace common
} // namespace firebolt
