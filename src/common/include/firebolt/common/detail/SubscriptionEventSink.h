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
#include <mutex>
#include <string>
#include <vector>

namespace firebolt {
namespace common {
namespace detail {

/**
 * Shared dispatch box connecting an EventRegistry listener to the typed
 * callbacks registered later through subscription wrappers' OnEvent().
 *
 * One sink is created per Subscribe() call: the raw listener registered with
 * the EventRegistry forwards every message to Dispatch(), and the
 * ISubscriptionState holds the same sink so wrappers can Add() handlers after
 * the subscription exists. The sink therefore lives exactly as long as the
 * registration does, and handlers registered through OnEvent() receive both
 * event payloads and cancellation (empty message) notifications.
 *
 * Handlers are invoked with the raw JSON-RPC event message; an empty message
 * signals cancellation. Dispatch copies the handler list under the lock and
 * invokes outside it, so a handler may safely register further handlers or
 * unsubscribe. A throwing handler does not prevent the remaining handlers
 * from running.
 */
class SubscriptionEventSink {
public:
    void Add(std::function<void(const std::string&)> handler) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_handlers.push_back(std::move(handler));
    }

    void Dispatch(const std::string& message) const {
        std::vector<std::function<void(const std::string&)>> handlers;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            handlers = m_handlers;
        }
        for (const auto& handler : handlers) {
            try {
                handler(message);
            } catch (...) {
                // A throwing handler must not starve the remaining listeners.
            }
        }
    }

private:
    mutable std::mutex m_mutex;
    std::vector<std::function<void(const std::string&)>> m_handlers;
};

} // namespace detail
} // namespace common
} // namespace firebolt
