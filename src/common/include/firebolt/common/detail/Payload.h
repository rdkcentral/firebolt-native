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

#include <cstdint>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "firebolt/common/FireboltOperation.h"

namespace firebolt {
namespace common {
namespace detail {

// Extracts the payload node from a JSON-RPC message.
// Responses unwrap "result", notifications/events unwrap "params", and a
// single-key {"value": X} envelope is unwrapped. Bare payloads pass through.
inline nlohmann::json ExtractPayload(const std::string& message) {
    auto node = nlohmann::json::parse(message, nullptr, false);
    if (node.is_discarded()) {
        return node;
    }
    if (node.is_object()) {
        if (node.contains("result")) {
            node = node["result"];
        } else if (node.contains("params")) {
            node = node["params"];
        }
    }
    if (node.is_object() && node.size() == 1 && node.contains("value")) {
        node = node["value"];
    }
    return node;
}

// Returns true when the message is a JSON object with a top-level "error"
// member (a JSON-RPC error response). Checking the parsed document avoids
// matching "error" inside result strings or nested payload members.
inline bool HasJsonRpcError(const std::string& message) {
    const auto node = nlohmann::json::parse(message, nullptr, false);
    return node.is_object() && node.contains("error");
}

// Returns the payload node with any remaining {"value": X} member unwrapped.
inline nlohmann::json ExtractValueNode(const nlohmann::json& node) {
    if (node.is_object() && node.contains("value")) {
        return node["value"];
    }
    return node;
}

inline nlohmann::json ExtractPayloadNode(const std::string& message) {
    return ExtractValueNode(ExtractPayload(message));
}

inline bool ExtractBoolPayload(const std::string& message) {
    return ExtractPayloadNode(message).get<bool>();
}

inline std::string ExtractStringPayload(const std::string& message) {
    return ExtractPayloadNode(message).get<std::string>();
}

inline uint64_t ExtractUInt64Payload(const std::string& message) {
    return ExtractPayloadNode(message).get<uint64_t>();
}

inline int64_t ExtractInt64Payload(const std::string& message) {
    return ExtractPayloadNode(message).get<int64_t>();
}

inline double ExtractDoublePayload(const std::string& message) {
    return ExtractPayloadNode(message).get<double>();
}

inline std::vector<std::string> ExtractStringVectorPayload(const std::string& message) {
    return ExtractPayloadNode(message).get<std::vector<std::string>>();
}

// Synchronous failure contract for typed operation Get() methods: blocks for
// the response, then throws OperationError on timeout/cancellation, a
// top-level JSON-RPC error member, or an unparseable payload — never a
// nlohmann exception. Returns the typed payload on success.
template <typename T>
T GetSyncResult(FireboltOperation& op, std::chrono::milliseconds timeout) {
    const std::string json = op.Get(timeout);
    if (json.empty()) {
        throw OperationError("Operation timed out or was cancelled");
    }
    if (op.HasError()) {
        const std::string error = op.GetError();
        throw OperationError(error.empty() ? "Operation failed" : error);
    }
    try {
        return ExtractPayloadNode(json).get<T>();
    } catch (const std::exception& e) {
        throw OperationError(std::string("Malformed operation response: ") + e.what());
    }
}

} // namespace detail
} // namespace common
} // namespace firebolt
