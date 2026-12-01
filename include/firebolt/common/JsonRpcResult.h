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

#include <string>
#include <type_traits>
#include <vector>

#include "FireboltObject.h"
#include "FireboltResult.h"

namespace firebolt {
namespace common {

// Helper trait to detect if a type is a vector
template<typename T>
struct is_vector : std::false_type {};
template<typename T, typename A>
struct is_vector<std::vector<T, A>> : std::true_type {};

/**
 * @brief Converts a full JSON-RPC response or event message into a typed result
 * @tparam T Model type read from the "result" member
 * @param jsonRpc Full JSON-RPC message string
 * @return Success with the model read from "result", or Failure from "error"
 */
template<typename T>
FireboltResult<T> ParseJsonRpcResult(const std::string& jsonRpc) {
    try {
        FireboltObject envelope;
        envelope.fromString(jsonRpc);

        if (envelope.has("error")) {
            FireboltObject error = envelope.getObject("error");
            return FireboltResult<T>::Failure(
                error.has("message") ? error.get<std::string>("message") : "Unknown error");
        }

        if (!envelope.has("result")) {
            return FireboltResult<T>::Failure("Response has no result");
        }

        // Handle void type - just return success without parsing
        if constexpr (std::is_same_v<T, void>) {
            return FireboltResult<void>::Success();
        }
        // Handle bool
        else if constexpr (std::is_same_v<T, bool>) {
            bool value = envelope.get<bool>("result");
            return FireboltResult<T>::Success(value);
        }
        // Handle uint64_t (unsigned)
        else if constexpr (std::is_same_v<T, uint64_t>) {
            uint64_t value = envelope.get<uint64_t>("result");
            return FireboltResult<T>::Success(value);
        }
        // Handle double
        else if constexpr (std::is_same_v<T, double>) {
            double value = envelope.get<double>("result");
            return FireboltResult<T>::Success(value);
        }
        // Handle std::string
        else if constexpr (std::is_same_v<T, std::string>) {
            std::string value = envelope.get<std::string>("result");
            return FireboltResult<T>::Success(value);
        }
        // Handle std::vector<T>
        else if constexpr (is_vector<T>::value) {
            using ElementType = typename T::value_type;
            std::vector<ElementType> value = envelope.get<std::vector<ElementType>>("result");
            return FireboltResult<T>::Success(value);
        }
        // Handle model types with fromObject()
        else {
            T model;
            model.fromObject(envelope.getObject("result"));
            return FireboltResult<T>::Success(model);
        }
    } catch (const std::exception& error) {
        return FireboltResult<T>::Failure(error.what());
    }
}

/**
 * @brief Converts a JSON-RPC event message into a typed event value
 *
 * Events may carry their payload in either "result" (notification) or "params" (event).
 * This function tries both fields to support different event formats.
 *
 * @tparam T Model type read from the "result" or "params" member
 * @param jsonRpc Full JSON-RPC event message string
 * @return Success with the model, or Failure if neither field is present
 */
template<typename T>
FireboltResult<T> ParseJsonRpcEvent(const std::string& jsonRpc) {
    try {
        FireboltObject envelope;
        envelope.fromString(jsonRpc);

        try {
            if (envelope.has("error")) {
                FireboltObject error = envelope.getObject("error");
                return FireboltResult<T>::Failure(
                    error.has("message") ? error.get<std::string>("message") : "Unknown error");
            }
        } catch (const std::exception&) {
            // Ignore error parsing failures
        }

        // Helper lambda to parse a field
        auto parseField = [&](const char* fieldName) -> FireboltResult<T> {
            // Handle void type - just return success without parsing
            if constexpr (std::is_same_v<T, void>) {
                return FireboltResult<void>::Success();
            }
            // Handle bool
            else if constexpr (std::is_same_v<T, bool>) {
                bool value = envelope.get<bool>(fieldName);
                return FireboltResult<T>::Success(value);
            }
            // Handle uint64_t (unsigned)
            else if constexpr (std::is_same_v<T, uint64_t>) {
                uint64_t value = envelope.get<uint64_t>(fieldName);
                return FireboltResult<T>::Success(value);
            }
            // Handle double
            else if constexpr (std::is_same_v<T, double>) {
                double value = envelope.get<double>(fieldName);
                return FireboltResult<T>::Success(value);
            }
            // Handle std::string
            else if constexpr (std::is_same_v<T, std::string>) {
                std::string value = envelope.get<std::string>(fieldName);
                return FireboltResult<T>::Success(value);
            }
            // Handle std::vector<T>
            else if constexpr (is_vector<T>::value) {
                using ElementType = typename T::value_type;
                std::vector<ElementType> value = envelope.get<std::vector<ElementType>>(fieldName);
                return FireboltResult<T>::Success(value);
            }
            // Handle model types with fromObject()
            else {
                T model;
                model.fromObject(envelope.getObject(fieldName));
                return FireboltResult<T>::Success(model);
            }
        };

        // Events can use either "result" (notification) or "params" (event) field
        try {
            if (envelope.has("result")) {
                return parseField("result");
            }
        } catch (const std::exception&) {
            // Continue to try params if result parsing fails
        }

        try {
            if (envelope.has("params")) {
                return parseField("params");
            }
        } catch (const std::exception&) {
            // Continue if params parsing fails
        }

        return FireboltResult<T>::Failure("Event has no result or params");
    } catch (const std::exception& error) {
        return FireboltResult<T>::Failure(error.what());
    }
}

} // namespace common
} // namespace firebolt
