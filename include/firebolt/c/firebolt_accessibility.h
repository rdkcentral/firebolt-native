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

#ifndef FIREBOLT_C_ACCESSIBILITY_H
#define FIREBOLT_C_ACCESSIBILITY_H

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

// Model: ClosedCaptionsSettings
typedef struct {
    bool enabled;
    const char* preferred_languages;  // Array as string (comma-separated or JSON)
} firebolt_accessibility_closed_captions_settings_t;

// Model: VoiceGuidanceSettings
typedef struct {
    bool enabled;
    double rate;  // Constraints: minimum=0.1, maximum=10
    bool navigation_hints;
} firebolt_accessibility_voice_guidance_settings_t;

// Interface version: 9.0
#define FIREBOLT_ACCESSIBILITY_VERSION 9.0

typedef void* firebolt_accessibility_handle_t;

firebolt_accessibility_handle_t firebolt_accessibility_create(firebolt_client_handle_t client);
void firebolt_accessibility_destroy(firebolt_accessibility_handle_t handle);

firebolt_version_info_t* firebolt_accessibility_get_version_info();

void firebolt_accessibility_get_audio_description(firebolt_accessibility_handle_t handle, bool* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_accessibility_get_closed_captions_settings(firebolt_accessibility_handle_t handle, firebolt_accessibility_closed_captions_settings_t* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_accessibility_get_high_contrast_u_i(firebolt_accessibility_handle_t handle, bool* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_accessibility_get_voice_guidance_settings(firebolt_accessibility_handle_t handle, firebolt_accessibility_voice_guidance_settings_t* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

firebolt_subscription_handle_t firebolt_accessibility_on_audio_description_changed(firebolt_accessibility_handle_t handle, bool* event_storage, firebolt_event_callback_t callback, void* user_data);

firebolt_subscription_handle_t firebolt_accessibility_on_closed_captions_settings_changed(firebolt_accessibility_handle_t handle, firebolt_accessibility_closed_captions_settings_t* event_storage, firebolt_event_callback_t callback, void* user_data);

firebolt_subscription_handle_t firebolt_accessibility_on_high_contrast_u_i_changed(firebolt_accessibility_handle_t handle, bool* event_storage, firebolt_event_callback_t callback, void* user_data);

firebolt_subscription_handle_t firebolt_accessibility_on_voice_guidance_settings_changed(firebolt_accessibility_handle_t handle, firebolt_accessibility_voice_guidance_settings_t* event_storage, firebolt_event_callback_t callback, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_ACCESSIBILITY_H
