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

#ifndef FIREBOLT_C_APPSESSION_H
#define FIREBOLT_C_APPSESSION_H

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

// Enum: RefreshRate (string-based for ABI stability)
// Valid values:
//   - "23.976"
//   - "24"
//   - "25"
//   - "29.97"
//   - "30"
//   - "50"
//   - "59.94"
//   - "60"
bool firebolt_appsession_refresh_rate_is_valid(const char* value);

// Interface version: 9.0
#define FIREBOLT_APPSESSION_VERSION 9.0

typedef void* firebolt_appsession_handle_t;

firebolt_appsession_handle_t firebolt_appsession_create(firebolt_client_handle_t client);
void firebolt_appsession_destroy(firebolt_appsession_handle_t handle);

firebolt_version_info_t* firebolt_appsession_get_version_info();

// Parameters for setOutputRefreshRate
typedef struct {
    const char* rate;
} firebolt_appsession_set_output_refresh_rate_params_t;

void firebolt_appsession_set_output_refresh_rate(firebolt_appsession_handle_t handle, const firebolt_appsession_set_output_refresh_rate_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for setAtmosLock
typedef struct {
    bool atmos_lock;
} firebolt_appsession_set_atmos_lock_params_t;

void firebolt_appsession_set_atmos_lock(firebolt_appsession_handle_t handle, const firebolt_appsession_set_atmos_lock_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for setLowLatencyMode
typedef struct {
    bool low_latency_mode;
} firebolt_appsession_set_low_latency_mode_params_t;

void firebolt_appsession_set_low_latency_mode(firebolt_appsession_handle_t handle, const firebolt_appsession_set_low_latency_mode_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_APPSESSION_H
