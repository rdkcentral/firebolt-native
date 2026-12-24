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

#include "CallbackDispatcher.h"

#include <atomic>
#include <condition_variable>
#include <deque>
#include <thread>

namespace firebolt {
namespace common {
namespace detail {

struct CallbackDispatcher::Impl {
    std::mutex mutex;
    std::condition_variable cv;
    std::deque<std::function<void()> > queue;
    std::atomic<std::thread::id> threadId;
};

CallbackDispatcher& CallbackDispatcher::instance() {
    // Leaked on purpose: a function-local static would be destroyed at
    // process exit while the detached thread may still be posting.
    static CallbackDispatcher* dispatcher = new CallbackDispatcher();
    return *dispatcher;
}

CallbackDispatcher::CallbackDispatcher()
    : m_impl(std::make_unique<Impl>()) {
    Impl* impl = m_impl.get();
    std::thread([impl] {
        {
            std::lock_guard<std::mutex> lock(impl->mutex);
            impl->threadId.store(std::this_thread::get_id());
        }
        for (;;) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(impl->mutex);
                impl->cv.wait(lock, [impl] { return !impl->queue.empty(); });
                task = std::move(impl->queue.front());
                impl->queue.pop_front();
            }
            // A throwing user callback must not unwind into this detached
            // thread: that would terminate the whole process.
            try {
                task();
            } catch (...) {
            }
        }
    }).detach();
}

CallbackDispatcher::~CallbackDispatcher() = default;

void CallbackDispatcher::post(std::function<void()> task) {
    {
        std::lock_guard<std::mutex> lock(m_impl->mutex);
        m_impl->queue.push_back(std::move(task));
    }
    m_impl->cv.notify_one();
}

void CallbackDispatcher::postOrRun(std::function<void()> task) {
    if (isCurrentThread()) {
        try {
            task();
        } catch (...) {
        }
        return;
    }
    post(std::move(task));
}

bool CallbackDispatcher::isCurrentThread() const {
    return std::this_thread::get_id() == m_impl->threadId.load();
}

} // namespace detail
} // namespace common
} // namespace firebolt
