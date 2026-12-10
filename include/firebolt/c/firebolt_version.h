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

#ifndef FIREBOLT_C_VERSION_H
#define FIREBOLT_C_VERSION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Common Version Info
// ============================================================================

// Common version info struct (shared across all interfaces)
typedef struct {
    uint32_t api_version;      // Packed semver (MAJOR << 16 | MINOR << 8 | PATCH)
    const char* feature_flags; // Feature flags string (e.g., "AE" for async+events)
} firebolt_version_info_t;

// Feature flags
#define FIREBOLT_FEATURE_ASYNC  (1 << 0)  // Async operations supported
#define FIREBOLT_FEATURE_EVENTS (1 << 1) // Event subscriptions supported

// Semver packing helper: FIREBOLT_PACK_VERSION(major, minor, patch)
#define FIREBOLT_PACK_VERSION(major, minor, patch) ((major) << 16 | (minor) << 8 | (patch))

// Get version info as a string (format: "version,flags")
const char* firebolt_get_version_string();

// C API version
#define FIREBOLT_C_API_VERSION 1

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_VERSION_H
