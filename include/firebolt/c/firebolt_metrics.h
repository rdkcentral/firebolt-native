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

#ifndef FIREBOLT_C_METRICS_H
#define FIREBOLT_C_METRICS_H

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

// Enum: ErrorType (string-based for ABI stability)
// Valid values:
//   - "network"
//   - "media"
//   - "restriction"
//   - "entitlement"
//   - "other"
bool firebolt_metrics_error_type_is_valid(const char* value);

// Interface version: 9.0
#define FIREBOLT_METRICS_VERSION 9.0

typedef void* firebolt_metrics_handle_t;

firebolt_metrics_handle_t firebolt_metrics_create(firebolt_client_handle_t client);
void firebolt_metrics_destroy(firebolt_metrics_handle_t handle);

firebolt_version_info_t* firebolt_metrics_get_version_info();

void firebolt_metrics_ready(firebolt_metrics_handle_t handle, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_metrics_sign_in(firebolt_metrics_handle_t handle, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_metrics_sign_out(firebolt_metrics_handle_t handle, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for startContent
typedef struct {
    const char* entity_id;
    const char* age_policy;
} firebolt_metrics_start_content_params_t;

void firebolt_metrics_start_content(firebolt_metrics_handle_t handle, const firebolt_metrics_start_content_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for stopContent
typedef struct {
    const char* entity_id;
    const char* age_policy;
} firebolt_metrics_stop_content_params_t;

void firebolt_metrics_stop_content(firebolt_metrics_handle_t handle, const firebolt_metrics_stop_content_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for page
typedef struct {
    const char* page_id;
    const char* age_policy;
} firebolt_metrics_page_params_t;

void firebolt_metrics_page(firebolt_metrics_handle_t handle, const firebolt_metrics_page_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for error
typedef struct {
    const char* type;
    const char* code;
    const char* description;
    bool visible;
    uint64_t parameters;
    const char* age_policy;
} firebolt_metrics_error_params_t;

void firebolt_metrics_error(firebolt_metrics_handle_t handle, const firebolt_metrics_error_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for mediaLoadStart
typedef struct {
    const char* entity_id;
    const char* age_policy;
} firebolt_metrics_media_load_start_params_t;

void firebolt_metrics_media_load_start(firebolt_metrics_handle_t handle, const firebolt_metrics_media_load_start_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for mediaPlay
typedef struct {
    const char* entity_id;
    const char* age_policy;
} firebolt_metrics_media_play_params_t;

void firebolt_metrics_media_play(firebolt_metrics_handle_t handle, const firebolt_metrics_media_play_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for mediaPlaying
typedef struct {
    const char* entity_id;
    const char* age_policy;
} firebolt_metrics_media_playing_params_t;

void firebolt_metrics_media_playing(firebolt_metrics_handle_t handle, const firebolt_metrics_media_playing_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for mediaPause
typedef struct {
    const char* entity_id;
    const char* age_policy;
} firebolt_metrics_media_pause_params_t;

void firebolt_metrics_media_pause(firebolt_metrics_handle_t handle, const firebolt_metrics_media_pause_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for mediaWaiting
typedef struct {
    const char* entity_id;
    const char* age_policy;
} firebolt_metrics_media_waiting_params_t;

void firebolt_metrics_media_waiting(firebolt_metrics_handle_t handle, const firebolt_metrics_media_waiting_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for mediaSeeking
typedef struct {
    const char* entity_id;
    double target;
    const char* age_policy;
} firebolt_metrics_media_seeking_params_t;

void firebolt_metrics_media_seeking(firebolt_metrics_handle_t handle, const firebolt_metrics_media_seeking_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for mediaSeeked
typedef struct {
    const char* entity_id;
    double position;
    const char* age_policy;
} firebolt_metrics_media_seeked_params_t;

void firebolt_metrics_media_seeked(firebolt_metrics_handle_t handle, const firebolt_metrics_media_seeked_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for mediaRateChanged
typedef struct {
    const char* entity_id;
    double rate;
    const char* age_policy;
} firebolt_metrics_media_rate_changed_params_t;

void firebolt_metrics_media_rate_changed(firebolt_metrics_handle_t handle, const firebolt_metrics_media_rate_changed_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for mediaRenditionChanged
typedef struct {
    const char* entity_id;
    double bitrate;
    double width;
    double height;
    const char* profile;
    const char* age_policy;
} firebolt_metrics_media_rendition_changed_params_t;

void firebolt_metrics_media_rendition_changed(firebolt_metrics_handle_t handle, const firebolt_metrics_media_rendition_changed_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for mediaEnded
typedef struct {
    const char* entity_id;
    const char* age_policy;
} firebolt_metrics_media_ended_params_t;

void firebolt_metrics_media_ended(firebolt_metrics_handle_t handle, const firebolt_metrics_media_ended_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for event
typedef struct {
    const char* schema;
    const char* data;
    const char* age_policy;
} firebolt_metrics_event_params_t;

void firebolt_metrics_event(firebolt_metrics_handle_t handle, const firebolt_metrics_event_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for appInfo
typedef struct {
    uint64_t build;
} firebolt_metrics_app_info_params_t;

void firebolt_metrics_app_info(firebolt_metrics_handle_t handle, const firebolt_metrics_app_info_params_t* params, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_METRICS_H
