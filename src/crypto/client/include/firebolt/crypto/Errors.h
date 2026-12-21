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

#include "Export.h"

#include <cstdint>

namespace firebolt {
namespace crypto {

/**
 * @brief Crypto error codes.
 *
 * Values match the CRYPTO_ERROR_* enumerators in crypto.proto exactly and
 * are passed through from the gateway unchanged. Never renumber; append new
 * enumerators with the same numeric values if the proto gains codes.
 *
 * @since 0.1.0
 */
enum class CryptoError : int32_t {
    NONE = 0,                          ///< CRYPTO_ERROR_NONE
    AUTHENTICATION_FAILED = 1,         ///< CRYPTO_ERROR_AUTHENTICATION_FAILED
    INVALID_PARAMETERS = 2,            ///< CRYPTO_ERROR_INVALID_PARAMETERS
    OPERATION_FAILED = 3,              ///< CRYPTO_ERROR_OPERATION_FAILED
    LOCATOR_NOT_AVAILABLE = 4,         ///< CRYPTO_ERROR_LOCATOR_NOT_AVAILABLE
    INVALID_KEY_NAME = 5,              ///< CRYPTO_ERROR_INVALID_KEY_NAME
    INVALID_KEY_TYPE = 6,              ///< CRYPTO_ERROR_INVALID_KEY_TYPE
    INVALID_KEY_ID = 7,                ///< CRYPTO_ERROR_INVALID_KEY_ID
    INVALID_SESSION_STATE = 8,         ///< CRYPTO_ERROR_INVALID_SESSION_STATE
    INVALID_INIT_DATA = 9,             ///< CRYPTO_ERROR_INVALID_INIT_DATA
    OVERSIZED_INPUT_DATA = 10,         ///< CRYPTO_ERROR_OVERSIZED_INPUT_DATA
    BUFFER_OVERFLOW = 11,              ///< CRYPTO_ERROR_BUFFER_OVERFLOW
    KEY_PROVISION_ERROR = 12,          ///< CRYPTO_ERROR_KEY_PROVISION_ERROR
    SEALED_KEY_EXPORT_ERROR = 13,      ///< CRYPTO_ERROR_SEALED_KEY_EXPORT_ERROR
};

/**
 * @brief Returns a human-readable name for a CryptoError value.
 * @param error The error value to convert.
 * @return Static string; "UNKNOWN" for unrecognized values.
 */
FIREBOLT_CRYPTO_API const char* toString(CryptoError error);

} // namespace crypto
} // namespace firebolt
