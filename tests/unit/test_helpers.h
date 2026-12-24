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

#include "MockTextTransport.h"

#include <atomic>
#include <chrono>
#include <functional>
#include <thread>

namespace firebolt {
namespace test {

/** Polls pred until it returns true or the timeout elapses. */
inline bool WaitFor(const std::function<bool()>& pred, std::chrono::milliseconds timeout = std::chrono::milliseconds(500)) {
    auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        if (pred()) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    return pred();
}

/**
 * Publishes a value from a callback running on another thread (dispatcher,
 * sender, ...). Publish() writes the payload and then release-stores the
 * ready flag; Wait() acquire-loads the flag before the caller reads value,
 * so the payload is never observed half-written. For single flags prefer
 * std::atomic<bool> directly.
 */
template <typename T>
struct PublishedValue {
    void Publish(const T& v) {
        value = v;
        ready.store(true, std::memory_order_release);
    }

    bool Wait() const {
        return WaitFor([this] { return ready.load(std::memory_order_acquire); });
    }

    T value{};
    std::atomic<bool> ready{false};
};

} // namespace test
} // namespace firebolt
