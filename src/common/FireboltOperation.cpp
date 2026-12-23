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

#include "firebolt/common/FireboltOperation.h"
#include "firebolt/common/IOperationState.h"

#include "src/CallbackDispatcher.h"

#include <mutex>

namespace firebolt {
namespace common {

namespace detail {

struct OperationCallbackBox {
    std::mutex mutex;
    OperationCallback success;
    OperationErrorCallback error;
    // Set when a callback has been dispatched for the current registration;
    // cleared whenever a new callback is stored so each registration fires at
    // most once even when completion and registration race.
    bool successFired = false;
    bool errorFired = false;
};

std::string ExtractErrorMessage(const std::string& response) {
    // Try to extract error message from JSON-RPC error format
    // Error response: {"jsonrpc":"2.0","error":{"code":-1,"message":"..."},"id":1}
    size_t errorStart = response.find("\"error\"");
    if (errorStart == std::string::npos) {
        return "Unknown error format";
    }

    size_t messageStart = response.find("\"message\"", errorStart);
    if (messageStart == std::string::npos) {
        return "Error without message";
    }

    size_t colonPos = response.find(":", messageStart);
    if (colonPos == std::string::npos) {
        return "Error without message separator";
    }

    size_t valueStart = response.find("\"", colonPos + 1);
    if (valueStart == std::string::npos) {
        return "Error without message value";
    }

    size_t valueEnd = response.find("\"", valueStart + 1);
    if (valueEnd == std::string::npos) {
        return "Error without message end";
    }

    return response.substr(valueStart + 1, valueEnd - valueStart - 1);
}

namespace {

/**
 * Routes a completed response to the registered user callback on the shared
 * dispatcher thread. The box is captured (not the FireboltOperation wrapper),
 * so a late response is safe even if the wrapper was destroyed. Each stored
 * callback is dispatched at most once; registering a new callback re-arms it.
 */
void DispatchCompletion(const std::shared_ptr<OperationCallbackBox>& box,
                        const std::string& responseJson) {
    const bool hasError = responseJson.find("\"error\"") != std::string::npos;

    OperationCallback success;
    OperationErrorCallback error;
    std::string errorMessage;
    {
        std::lock_guard<std::mutex> lock(box->mutex);
        if (hasError) {
            if (box->error && !box->errorFired) {
                box->errorFired = true;
                error = box->error;
                errorMessage = ExtractErrorMessage(responseJson);
            }
        } else {
            if (box->success && !box->successFired) {
                box->successFired = true;
                success = box->success;
            }
        }
    }

    if (hasError) {
        if (error) {
            CallbackDispatcher::instance().post(
                [error, errorMessage]() mutable { error(errorMessage); });
        }
    } else if (success) {
        CallbackDispatcher::instance().post(
            [success, responseJson]() mutable { success(responseJson); });
    }
}

} // namespace

} // namespace detail

FireboltOperation::FireboltOperation(std::shared_ptr<IOperationState> state)
    : m_state(std::move(state))
    , m_callbacks(std::make_shared<detail::OperationCallbackBox>()) {
    if (!m_state) {
        return;
    }

    // Register the completion dispatcher up front so OnError works without a
    // prior Then(). The lambda captures the callback box, never `this`: the
    // operation state can outlive this wrapper (it is held by the client's
    // pending-request map until the response arrives).
    auto box = m_callbacks;
    m_state->OnComplete([box](const std::string& responseJson) {
        detail::DispatchCompletion(box, responseJson);
    });
}

FireboltOperation::~FireboltOperation() = default;

bool FireboltOperation::HasError() const {
    if (!m_state) {
        return true;
    }

    // Check if the response contains an error
    std::string response = m_state->GetResponse();

    // Simple check for JSON-RPC error format
    // Error response: {"jsonrpc":"2.0","error":{"code":-1,"message":"..."},"id":1}
    return response.find("\"error\"") != std::string::npos;
}

std::string FireboltOperation::GetError() const {
    if (!m_state) {
        return "Invalid operation";
    }

    std::string response = m_state->GetResponse();

    // Check if response contains error
    if (response.find("\"error\"") == std::string::npos) {
        return ""; // No error
    }

    return detail::ExtractErrorMessage(response);
}

void FireboltOperation::Then(OperationCallback callback) {
    if (m_callbacks) {
        std::lock_guard<std::mutex> lock(m_callbacks->mutex);
        m_callbacks->success = std::move(callback);
        m_callbacks->successFired = false;
    }

    InvokeIfCompleted();
}

void FireboltOperation::OnError(OperationErrorCallback callback) {
    if (m_callbacks) {
        std::lock_guard<std::mutex> lock(m_callbacks->mutex);
        m_callbacks->error = std::move(callback);
        m_callbacks->errorFired = false;
    }

    InvokeIfCompleted();
}

void FireboltOperation::InvokeIfCompleted() {
    if (!m_state || !m_state->IsCompleted()) {
        return;
    }
    // A cancelled operation completes with an empty response; there is no
    // result or error to dispatch.
    const std::string response = m_state->GetResponse();
    if (response.empty()) {
        return;
    }
    detail::DispatchCompletion(m_callbacks, response);
}

std::string FireboltOperation::extractErrorMessage(const std::string& response) {
    return detail::ExtractErrorMessage(response);
}

} // namespace common
} // namespace firebolt
