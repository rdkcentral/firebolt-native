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
#include <firebolt/common/detail/Payload.h>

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
    // Error response: {"jsonrpc":"2.0","error":{"code":-1,"message":"..."},"id":1}
    const auto node = nlohmann::json::parse(response, nullptr, false);
    if (node.is_discarded() || !node.is_object()) {
        return "Unknown error format";
    }
    const auto errorIt = node.find("error");
    if (errorIt == node.end() || !errorIt->is_object()) {
        return "Unknown error format";
    }
    const auto& error = *errorIt;
    if (error.contains("message") && error["message"].is_string()) {
        return error["message"].get<std::string>();
    }
    if (error.contains("code") && error["code"].is_number()) {
        return "Error code " + std::to_string(error["code"].get<int64_t>());
    }
    return "Error without message";
}

namespace {

/**
 * Routes a completed response to the registered user callback on the shared
 * dispatcher thread. The box is captured (not the FireboltOperation wrapper),
 * so a late response is safe even if the wrapper was destroyed. Each stored
 * callback is dispatched at most once; registering a new callback re-arms it.
 */
// Builds a synthetic JSON-RPC error envelope for client-side failures
// (e.g. a result payload that failed to deserialize in a typed wrapper).
std::string MakeLocalErrorJson(const std::string& message) {
    return "{\"jsonrpc\":\"2.0\",\"error\":{\"code\":-32603,"
           "\"message\":" + nlohmann::json(message).dump() + "}}";
}

void DispatchCompletion(const std::shared_ptr<OperationCallbackBox>& box,
                        const std::string& responseJson) {
    const bool hasError = HasJsonRpcError(responseJson);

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
        // Terminal dispatch: release the stored callbacks. Typed-operation
        // Then() wrappers capture their Impl in the stored lambda, and Impl
        // owns this operation and its callback box — keeping the callback
        // would leave a reference cycle alive after completion.
        // The error callback stays armed on a real success dispatch: a typed
        // wrapper may still route a local parse failure through
        // ReportLocalError() after the success callback runs. It holds no
        // reference back to the Impl, so it cannot recreate the cycle.
        // Empty responses (cancelled/abandoned operations) release it too.
        box->success = nullptr;
        if (hasError || responseJson.empty()) {
            box->error = nullptr;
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

struct FireboltOperation::Impl {
    std::shared_ptr<IOperationState> state;
    std::shared_ptr<detail::OperationCallbackBox> callbacks;
    // Set when a typed wrapper fails to deserialize a successful response;
    // late-registered callbacks must see the error, not the raw response.
    // Written on the dispatcher thread (ReportLocalError) and read from
    // arbitrary caller threads (HasError/GetError/InvokeIfCompleted), so it
    // is guarded by localErrorMutex.
    std::string localError;
    mutable std::mutex localErrorMutex;

    std::string LocalError() const {
        std::lock_guard<std::mutex> lock(localErrorMutex);
        return localError;
    }

    void SetLocalError(const std::string& message) {
        std::lock_guard<std::mutex> lock(localErrorMutex);
        if (localError.empty()) {
            localError = message;
        }
    }

    explicit Impl(std::shared_ptr<IOperationState> s)
        : state(std::move(s))
        , callbacks(std::make_shared<detail::OperationCallbackBox>()) {
        if (!state) {
            return;
        }

        // Register the completion dispatcher up front so OnError works without
        // a prior Then(). The lambda captures the callback box, never `this`:
        // the operation state can outlive this wrapper (it is held by the
        // client's pending-request map until the response arrives).
        auto box = callbacks;
        state->OnComplete([box](const std::string& responseJson) {
            detail::DispatchCompletion(box, responseJson);
        });
    }

    // Delivers the stored response to a just-registered callback when the
    // operation already completed before registration.
    void InvokeIfCompleted() {
        if (!state || !state->IsCompleted()) {
            return;
        }
        // A cancelled operation completes with an empty response; there is no
        // result or error to dispatch. Release stored callbacks so wrappers
        // that capture Impl in their Then() lambda do not form a reference
        // cycle.
        std::string response = state->GetResponse();
        if (response.empty()) {
            if (callbacks) {
                std::lock_guard<std::mutex> lock(callbacks->mutex);
                callbacks->success = nullptr;
                callbacks->error = nullptr;
            }
            return;
        }
        const std::string localErrorMsg = LocalError();
        if (!localErrorMsg.empty()) {
            response = detail::MakeLocalErrorJson(localErrorMsg);
        }
        detail::DispatchCompletion(callbacks, response);
    }
};

FireboltOperation::FireboltOperation(std::shared_ptr<IOperationState> state)
    : m_impl(std::make_unique<Impl>(std::move(state))) {
}

FireboltOperation::FireboltOperation(FireboltOperation&&) noexcept = default;
FireboltOperation& FireboltOperation::operator=(FireboltOperation&&) noexcept = default;

FireboltOperation::~FireboltOperation() = default;

bool FireboltOperation::IsValid() const {
    return m_impl && m_impl->state != nullptr;
}

bool FireboltOperation::IsCompleted() const {
    return m_impl && m_impl->state && m_impl->state->IsCompleted();
}

bool FireboltOperation::HasError() const {
    if (!m_impl || !m_impl->state) {
        return true;
    }

    // A local processing failure (e.g. malformed typed payload) is an error
    // even though the wire response itself was a success.
    if (!m_impl->LocalError().empty()) {
        return true;
    }

    // Check if the response is a JSON-RPC error (top-level "error" member)
    std::string response = m_impl->state->GetResponse();
    return detail::HasJsonRpcError(response);
}

std::string FireboltOperation::GetError() const {
    if (!m_impl || !m_impl->state) {
        return "Invalid operation";
    }

    const std::string localError = m_impl->LocalError();
    if (!localError.empty()) {
        return localError;
    }

    std::string response = m_impl->state->GetResponse();

    // Check if response is a JSON-RPC error
    if (!detail::HasJsonRpcError(response)) {
        return ""; // No error
    }

    return detail::ExtractErrorMessage(response);
}

void FireboltOperation::Then(OperationCallback callback) {
    if (m_impl && m_impl->callbacks) {
        std::lock_guard<std::mutex> lock(m_impl->callbacks->mutex);
        m_impl->callbacks->success = std::move(callback);
        m_impl->callbacks->successFired = false;
    }

    if (m_impl) {
        m_impl->InvokeIfCompleted();
    }
}

void FireboltOperation::OnError(OperationErrorCallback callback) {
    if (m_impl && m_impl->callbacks) {
        std::lock_guard<std::mutex> lock(m_impl->callbacks->mutex);
        m_impl->callbacks->error = std::move(callback);
        m_impl->callbacks->errorFired = false;
    }

    if (m_impl) {
        m_impl->InvokeIfCompleted();
    }
}

void FireboltOperation::ReportLocalError(const std::string& message) {
    if (!m_impl || !m_impl->state || !m_impl->state->IsCompleted()) {
        return;
    }
    // Synthesize a JSON-RPC error envelope so DispatchCompletion takes the
    // error path: it fires the registered error callback at most once and
    // releases the stored callbacks like any other terminal dispatch.
    // localError lets late-registered callbacks and error queries observe
    // the same failure.
    m_impl->SetLocalError(message);
    detail::DispatchCompletion(m_impl->callbacks, detail::MakeLocalErrorJson(message));
}

bool FireboltOperation::Cancel() {
    if (!m_impl || !m_impl->state) {
        return false;
    }
    const bool cancelled = m_impl->state->Cancel();
    if (cancelled && m_impl->callbacks) {
        // Cancellation never reaches DispatchCompletion; release the stored
        // callbacks here so typed-operation Then() wrappers capturing Impl do
        // not form a reference cycle.
        std::lock_guard<std::mutex> lock(m_impl->callbacks->mutex);
        m_impl->callbacks->success = nullptr;
        m_impl->callbacks->error = nullptr;
    }
    return cancelled;
}

std::string FireboltOperation::Get(std::chrono::milliseconds timeout) {
    if (!m_impl || !m_impl->state) {
        return "";
    }

    // Block on internal state until completion or timeout
    std::string responseJson = m_impl->state->Get(timeout);

    if (responseJson.empty()) {
        return "";
    }

    return responseJson;
}

} // namespace common
} // namespace firebolt
