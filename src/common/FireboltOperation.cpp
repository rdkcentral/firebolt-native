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

namespace firebolt {
namespace common {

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

    return extractErrorMessage(response);
}

void FireboltOperation::Then(OperationCallback callback) {
    m_successCallback = callback;
    
    // Register completion handler that dispatches to appropriate callback
    if (!m_state) {
        return;
    }

    m_state->OnComplete([this](const std::string& responseJson) {
        // Check if response contains error
        bool hasError = responseJson.find("\"error\"") != std::string::npos;
        
        if (hasError) {
            // Call error callback if set
            if (m_errorCallback) {
                m_errorCallback(extractErrorMessage(responseJson));
            }
        } else {
            // Call success callback if set
            if (m_successCallback) {
                m_successCallback(responseJson);
            }
        }
    });
}

void FireboltOperation::OnError(OperationErrorCallback callback) {
    m_errorCallback = callback;
}

std::string FireboltOperation::extractErrorMessage(const std::string& response) {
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

} // namespace common
} // namespace firebolt
