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

// Internal callback dispatcher shared by firebolt-common sources. Lives under
// src/ (never installed, never on a public include path) and hides its state
// behind Pimpl so the class layout carries no ABI surface.

#include <functional>
#include <memory>

namespace firebolt {
namespace common {
namespace detail {

/**
 * Runs user callbacks on a dedicated thread, off whatever thread completed
 * the operation or delivered the event.
 *
 * Synchronous transports deliver responses inside transport->send() or the
 * receive callback; running user callbacks inline would let a blocking
 * callback stall response processing or transport sends. A single thread
 * keeps per-source callback ordering and bounds the thread count; the
 * accepted trade-off is that a blocking callback delays later callbacks.
 */
class CallbackDispatcher {
public:
    static CallbackDispatcher& instance();

    ~CallbackDispatcher();

    CallbackDispatcher(const CallbackDispatcher&) = delete;
    CallbackDispatcher& operator=(const CallbackDispatcher&) = delete;

    void post(std::function<void()> task);

    /**
     * Runs @p task on the calling thread when already on the dispatcher
     * thread, otherwise posts it. Used by teardown paths that must wait for
     * in-flight callbacks: posting from the dispatcher thread itself would
     * deadlock the wait.
     */
    void postOrRun(std::function<void()> task);

    bool isCurrentThread() const;

private:
    CallbackDispatcher();

    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace detail
} // namespace common
} // namespace firebolt
