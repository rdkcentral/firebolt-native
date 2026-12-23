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
#include <chrono>
#include <string>
#include <memory>
#include "IOperationState.h"

namespace firebolt {
namespace common {

/**
 * @brief Callback type for operation success
 * Callback receives the JSON-RPC response as a string
 */
using OperationCallback = std::function<void(const std::string&)>;

/**
 * @brief Callback type for operation errors
 * Callback receives the error message string
 */
using OperationErrorCallback = std::function<void(const std::string&)>;

namespace detail {
// Holds the user callbacks so the completion dispatcher registered on the
// operation state can reach them without capturing the wrapper. Complete
// only in the .cpp; shared ownership keeps callbacks valid until the state
// completes even if the wrapper is destroyed first.
struct OperationCallbackBox;
}

/**
 * @brief Wrapper for a pending Firebolt request
 *
 * Represents a pending request that will eventually complete with a JSON-RPC
 * response string. Provides both callback-based async consumption and blocking
 * sync consumption with timeout.
 *
 * Generated interfaces handle conversion from string to typed models.
 */
class FireboltOperation {
public:
    explicit FireboltOperation(std::shared_ptr<IOperationState> state);

    // Out-of-line: CallbackBox is complete only in the .cpp.
    ~FireboltOperation();

    // Disable copy
    FireboltOperation(const FireboltOperation&) = delete;
    FireboltOperation& operator=(const FireboltOperation&) = delete;

    // Enable move
    FireboltOperation(FireboltOperation&&) noexcept = default;
    FireboltOperation& operator=(FireboltOperation&&) noexcept = default;

    /**
     * @brief Checks if the operation is valid
     * @return true if valid, false if invalid
     */
    bool IsValid() const {
        return m_state != nullptr;
    }

    /**
     * @brief Checks if the operation is completed
     * @return true if completed, false if pending
     */
    bool IsCompleted() const {
        return m_state ? m_state->IsCompleted() : false;
    }

    /**
     * @brief Checks if the operation has an error
     * @return true if error exists, false otherwise
     */
    bool HasError() const;

    /**
     * @brief Gets the error description if an error exists
     * @return Error message string, empty if no error
     */
    std::string GetError() const;

    /**
     * @brief Cancels the operation
     * @return true if cancellation succeeded, false otherwise
     */
    bool Cancel() {
        return m_state ? m_state->Cancel() : false;
    }

    /**
     * @brief Registers a callback for async success
     * @param callback Function to call when operation completes successfully with JSON-RPC response string.
     *        Runs on an internal dispatcher thread, never on the transport thread.
     */
    void Then(OperationCallback callback);

    /**
     * @brief Registers a callback for async errors
     * @param callback Function to call when operation fails with error message.
     *        Runs on an internal dispatcher thread, never on the transport thread.
     */
    void OnError(OperationErrorCallback callback);

    /**
     * @brief Blocks until operation completes or timeout expires
     * @param timeout Maximum time to wait
     * @return JSON-RPC response string
     */
    std::string Get(std::chrono::milliseconds timeout) {
        if (!m_state) {
            return "";
        }

        // Block on internal state until completion or timeout
        std::string responseJson = m_state->Get(timeout);

        if (responseJson.empty()) {
            return "";
        }

        return responseJson;
    }

private:
    std::shared_ptr<IOperationState> m_state;
    std::shared_ptr<detail::OperationCallbackBox> m_callbacks;

    // Delivers the stored response to a just-registered callback when the
    // operation already completed before registration.
    void InvokeIfCompleted();

    static std::string extractErrorMessage(const std::string& response);
};

} // namespace common
} // namespace firebolt
