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
#include <stdexcept>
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

/**
 * @brief Exception thrown by synchronous operation getters on failure
 *
 * Thrown by typed operation Get() methods when the operation times out, is
 * cancelled, returns a JSON-RPC error, or yields an unparseable payload.
 * Callers may inspect HasError()/GetError() before calling Get() to handle
 * failures without exceptions.
 */
class OperationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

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

    // Enable move. Out-of-line: Impl is complete only in the .cpp, so
    // defaulted move ops cannot be instantiated by consumers (GCC/libstdc++
    // rejects unique_ptr<Impl> moves with an incomplete Impl).
    FireboltOperation(FireboltOperation&&) noexcept;
    FireboltOperation& operator=(FireboltOperation&&) noexcept;

    /**
     * @brief Checks if the operation is valid
     * @return true if valid, false if invalid
     */
    bool IsValid() const;

    /**
     * @brief Checks if the operation is completed
     * @return true if completed, false if pending
     */
    bool IsCompleted() const;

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
    // Out-of-line: needs the complete callback box to release stored
    // callbacks on this terminal path.
    bool Cancel();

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
     * @brief Reports a client-side processing failure through the error channel
     *
     * Used by typed operation wrappers when a successful response cannot be
     * parsed into the expected payload. Dispatches the registered OnError
     * callback on the internal dispatcher thread; no-op when no error
     * callback is registered or the operation has not completed.
     */
    void ReportLocalError(const std::string& message);

    /**
     * @brief Blocks until operation completes or timeout expires
     * @param timeout Maximum time to wait
     * @return JSON-RPC response string
     */
    std::string Get(std::chrono::milliseconds timeout);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace common
} // namespace firebolt
