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

#include "firebolt/crypto/Errors.h"

namespace firebolt {
namespace crypto {

const char* toString(CryptoError error) {
    switch (error) {
        case CryptoError::NONE: return "NONE";
        case CryptoError::AUTHENTICATION_FAILED: return "AUTHENTICATION_FAILED";
        case CryptoError::INVALID_PARAMETERS: return "INVALID_PARAMETERS";
        case CryptoError::OPERATION_FAILED: return "OPERATION_FAILED";
        case CryptoError::LOCATOR_NOT_AVAILABLE: return "LOCATOR_NOT_AVAILABLE";
        case CryptoError::INVALID_KEY_NAME: return "INVALID_KEY_NAME";
        case CryptoError::INVALID_KEY_TYPE: return "INVALID_KEY_TYPE";
        case CryptoError::INVALID_KEY_ID: return "INVALID_KEY_ID";
        case CryptoError::INVALID_SESSION_STATE: return "INVALID_SESSION_STATE";
        case CryptoError::INVALID_INIT_DATA: return "INVALID_INIT_DATA";
        case CryptoError::OVERSIZED_INPUT_DATA: return "OVERSIZED_INPUT_DATA";
        case CryptoError::BUFFER_OVERFLOW: return "BUFFER_OVERFLOW";
        case CryptoError::KEY_PROVISION_ERROR: return "KEY_PROVISION_ERROR";
        case CryptoError::SEALED_KEY_EXPORT_ERROR: return "SEALED_KEY_EXPORT_ERROR";
        default: return "UNKNOWN";
    }
}

} // namespace crypto
} // namespace firebolt
