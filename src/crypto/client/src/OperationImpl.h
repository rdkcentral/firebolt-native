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

// Internal operation implementation. Not part of the public API; the public
// typed operation classes (LoadKeyOperation, ...) delegate to instances of
// this template through CryptoOperation.

#include "firebolt/crypto/CryptoOperation.h"

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <functional>
#include <mutex>
#include <optional>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace firebolt {
namespace crypto {

namespace detail {

/**
 * Runs user callbacks on a dedicated thread, off whatever thread completed
 * the operation.
 *
 * Synchronous transports (e.g. SecureTransport) deliver the response inside
 * transport->send(), which the client's sender thread performs; operation
 * completion — and therefore user Then/OnError callbacks — would otherwise
 * run inline on that sole sender. A callback that blocks (for example in
 * get() waiting on a follow-up operation) would stall every later request.
 *
 * A single thread keeps per-operation callback ordering and bounds the
 * thread count; the accepted trade-off is that a blocking callback delays
 * callbacks of later completions.
 */
class CallbackDispatcher {
public:
    static CallbackDispatcher& instance() {
        // Leaked on purpose: a function-local static would be destroyed at
        // process exit while the detached thread may still be posting.
        static CallbackDispatcher* dispatcher = new CallbackDispatcher();
        return *dispatcher;
    }

    void post(std::function<void()> task) {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_queue.push_back(std::move(task));
        }
        m_cv.notify_one();
    }

private:
    CallbackDispatcher() {
        std::thread([this] { run(); }).detach();
    }

    void run() {
        for (;;) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(m_mutex);
                m_cv.wait(lock, [this] { return !m_queue.empty(); });
                task = std::move(m_queue.front());
                m_queue.pop_front();
            }
            // A throwing user callback must not unwind into this detached
            // thread: that would terminate the whole process. The operation
            // is already complete, so the exception is simply dropped.
            try {
                task();
            } catch (...) {
            }
        }
    }

    std::mutex m_mutex;
    std::condition_variable m_cv;
    std::deque<std::function<void()> > m_queue;
};

} // namespace detail

/** Marker result type for operations that produce no payload. */
struct VoidResult {};

template <typename ResultT, typename ThenCallback>
class TypedOperationImpl : public CryptoOperation {
public:
    bool Then(std::function<void(const uint8_t* data, size_t size)> callback) override {
        std::function<void(const uint8_t*, size_t)> toInvoke;
        const uint8_t* data = nullptr;
        size_t size = 0;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_done) {
                // Callbacks registered after completion must not stay
                // stored: invoke matching ones locally, discard the rest.
                if (!m_error.has_value() && callback) {
                    toInvoke = std::move(callback);
                    data = m_payload.data();
                    size = m_payload.size();
                }
            } else {
                // Swap rather than assign: the replaced callback's captures
                // are destroyed with the parameter after the lock is released.
                // Destroying them under m_mutex can re-enter completeError()
                // through teardown and deadlock.
                m_rawThen.swap(callback);
            }
        }
        if (toInvoke) toInvoke(data, size);
        return true;
    }

    bool OnError(std::function<void(CryptoError error)> callback) override {
        std::function<void(CryptoError)> toInvoke;
        CryptoError error = CryptoError::NONE;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_done) {
                if (m_error.has_value() && callback) {
                    toInvoke = std::move(callback);
                    error = *m_error;
                }
            } else {
                m_onError.swap(callback);
            }
        }
        if (toInvoke) toInvoke(error);
        return true;
    }

    bool get(uint8_t* outData, size_t* outSize, uint32_t timeoutMs) override {
        std::unique_lock<std::mutex> lock(m_mutex);
        if (!m_cv.wait_for(lock, std::chrono::milliseconds(timeoutMs),
                           [this] { return m_done; })) {
            return false;
        }
        if (m_error.has_value() || outData == nullptr || outSize == nullptr) {
            return false;
        }
        if (*outSize < m_payload.size()) {
            *outSize = m_payload.size();
            return false;
        }
        if (!m_payload.empty()) {
            std::memcpy(outData, m_payload.data(), m_payload.size());
        }
        *outSize = m_payload.size();
        return true;
    }

    bool isComplete() const override {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_done;
    }

    std::optional<CryptoError> getError() const override {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_error;
    }

    /** Registers the type-safe success callback used by the public wrapper. */
    void setThen(ThenCallback callback) {
        ThenCallback toInvoke;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_done) {
                // Already terminal: invoke on success, discard otherwise.
                if (!m_error.has_value()) {
                    toInvoke = std::move(callback);
                }
            } else {
                m_typedThen.swap(callback);
            }
        }
        invokeThen(toInvoke);
    }

    /** Completes the operation successfully with a parsed result. */
    void complete(ResultT result, std::vector<uint8_t> payload) {
        ThenCallback typedThen;
        std::function<void(const uint8_t*, size_t)> rawThen;
        std::function<void(CryptoError)> onError;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_done) return;
            m_result = std::move(result);
            m_payload = std::move(payload);
            m_done = true;
            typedThen = std::move(m_typedThen);
            rawThen = std::move(m_rawThen);
            onError = std::move(m_onError);
        }
        m_cv.notify_all();
        if (!typedThen && !rawThen && !onError) return;
        // User callbacks run on the dispatcher thread, not on the completing
        // thread: for synchronous transports completion happens inside
        // transport->send() on the sender thread, and a blocking callback
        // (e.g. get() on a follow-up) must not stall it. Result and payload
        // are copied into the task so they stay valid after this impl dies.
        detail::CallbackDispatcher::instance().post(
            [typedThen = std::move(typedThen),
             rawThen = std::move(rawThen),
             onError = std::move(onError),
             result = m_result,
             payload = m_payload]() mutable {
                if (typedThen) {
                    if constexpr (std::is_same_v<ThenCallback, std::function<void()>>) {
                        typedThen();
                    } else {
                        typedThen(result);
                    }
                }
                if (rawThen) rawThen(payload.data(), payload.size());
                (void)onError;
            });
    }

    /** Completes the operation with a gateway-reported error. */
    void completeError(CryptoError error) {
        ThenCallback typedThen;
        std::function<void(const uint8_t*, size_t)> rawThen;
        std::function<void(CryptoError)> onError;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (m_done) return;
            m_error = error;
            m_done = true;
            // Success callbacks can never fire after a terminal failure;
            // release their captures alongside the error callback.
            typedThen = std::move(m_typedThen);
            rawThen = std::move(m_rawThen);
            onError = std::move(m_onError);
        }
        m_cv.notify_all();
        (void)typedThen;
        (void)rawThen;
        if (!onError) return;
        detail::CallbackDispatcher::instance().post(
            [onError = std::move(onError), error]() mutable {
                onError(error);
            });
    }

private:
    void invokeThen(const ThenCallback& callback) {
        if (!callback) return;
        if constexpr (std::is_same_v<ThenCallback, std::function<void()>>) {
            callback();
        } else {
            callback(m_result);
        }
    }

    mutable std::mutex m_mutex;
    std::condition_variable m_cv;
    bool m_done = false;
    std::optional<CryptoError> m_error;
    ResultT m_result{};
    std::vector<uint8_t> m_payload;
    std::function<void(const uint8_t*, size_t)> m_rawThen;
    ThenCallback m_typedThen{};
    std::function<void(CryptoError)> m_onError;
};

} // namespace crypto
} // namespace firebolt
