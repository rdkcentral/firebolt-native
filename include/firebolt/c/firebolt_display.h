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

#ifndef FIREBOLT_C_DISPLAY_H
#define FIREBOLT_C_DISPLAY_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Type Definitions
// ============================================================================

// Forward declaration for client handle
typedef void* firebolt_client_handle_t;

// Include common headers
#include "firebolt/c/firebolt_version.h"
#include "firebolt/c/firebolt_subscription.h"

// ============================================================================
// Error Handling
// ============================================================================

// Error information structure
// Passed to callbacks when operations fail
typedef struct {
    int code;              // Error code (0 = success, negative = error)
    char message[256];     // Human-readable error message
} firebolt_error_t;

// ============================================================================
// Callback Types
// ============================================================================

// Generic callback for async operations
// result_storage: Pointer to caller-provided storage, filled in on success
// error: Error information (null on success)
// user_data: User-provided context
typedef void (*firebolt_callback_t)(void* result_storage, const firebolt_error_t* error, void* user_data);

// Event callback
// event_storage: Pointer to caller-provided storage, filled in with event data
// cancelled: True if event was cancelled
// user_data: User-provided context
typedef void (*firebolt_event_callback_t)(void* event_storage, bool cancelled, void* user_data);

// ============================================================================
// Model Structs
// ============================================================================

// Note: C structs have fixed-size fields. Adding fields requires creating a new struct version
// to maintain ABI stability. For models with arrays or complex structures, opaque handles
// are used instead of C structs.

// ============================================================================
// Handle Lifecycle
// ============================================================================

// IMPORTANT: All handles must be explicitly destroyed to avoid memory leaks.
// - Create: Use *_create() functions
// - Use: Pass handle to API functions
// - Destroy: Call *_destroy() functions when done
// Example:
//   handle_t handle = module_create(client);
//   // ... use handle ...
//   module_destroy(handle);

// Enum: ColorimetryValue (string-based for ABI stability)
// Valid values:
//   - "bt709"
//   - "bt2020"
bool firebolt_display_colorimetry_value_is_valid(const char* value);

// Enum: VideoResolution (string-based for ABI stability)
// Valid values:
//   - "720p50"
//   - "720p60"
//   - "1080p50"
//   - "1080p60"
//   - "2160p50"
//   - "2160p60"
bool firebolt_display_video_resolution_is_valid(const char* value);

// Model: PhysicalSize
typedef struct {
    uint64_t width;
    uint64_t height;
} firebolt_display_physical_size_t;

// Model: Resolution
typedef struct {
    uint64_t width;
    uint64_t height;
} firebolt_display_resolution_t;

// Interface version: 9.0
#define FIREBOLT_DISPLAY_VERSION 9.0

typedef void* firebolt_display_handle_t;

firebolt_display_handle_t firebolt_display_create(firebolt_client_handle_t client);
void firebolt_display_destroy(firebolt_display_handle_t handle);

firebolt_version_info_t* firebolt_display_get_version_info();

void firebolt_display_size(firebolt_display_handle_t handle, firebolt_display_physical_size_t* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_display_max_resolution(firebolt_display_handle_t handle, firebolt_display_resolution_t* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_display_edid(firebolt_display_handle_t handle, const char** result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_display_connected(firebolt_display_handle_t handle, bool* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_DISPLAY_H
