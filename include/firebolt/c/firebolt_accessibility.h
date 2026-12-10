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

// Include common version info
#include "firebolt/c/firebolt_version.h"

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
    const char* preferredLanguages;  // Array as string (comma-separated or JSON)
} firebolt_accessibility_closed_captions_settings_t;

// Model: VoiceGuidanceSettings
typedef struct {
    bool enabled;
    double rate;  // Constraints: minimum=0.1, maximum=10
    bool navigationHints;
} firebolt_accessibility_voice_guidance_settings_t;

// Event: onAudioDescriptionChanged
typedef void (*firebolt_accessibility_on_audio_description_changed_callback_t)(bool event_data, bool cancelled, void* user_data);

// Event: onClosedCaptionsSettingsChanged
typedef void (*firebolt_accessibility_on_closed_captions_settings_changed_callback_t)(const firebolt_accessibility_closed_captions_settings_t* event_data, bool cancelled, void* user_data);

// Event: onHighContrastUIChanged
typedef void (*firebolt_accessibility_on_high_contrast_u_i_changed_callback_t)(bool event_data, bool cancelled, void* user_data);

// Event: onVoiceGuidanceSettingsChanged
typedef void (*firebolt_accessibility_on_voice_guidance_settings_changed_callback_t)(const firebolt_accessibility_voice_guidance_settings_t* event_data, bool cancelled, void* user_data);

// Interface version: 9.0
#define FIREBOLT_ACCESSIBILITY_VERSION 9.0

typedef void* firebolt_accessibility_handle_t;

firebolt_accessibility_handle_t firebolt_accessibility_create(firebolt_client_handle_t client);
void firebolt_accessibility_destroy(firebolt_accessibility_handle_t handle);

firebolt_version_info_t* firebolt_accessibility_get_version_info();

bool firebolt_accessibility_get_audio_description(firebolt_accessibility_handle_t handle, bool* out);

bool firebolt_accessibility_get_closed_captions_settings(firebolt_accessibility_handle_t handle, firebolt_accessibility_closed_captions_settings_t* out);

bool firebolt_accessibility_get_high_contrast_u_i(firebolt_accessibility_handle_t handle, bool* out);

bool firebolt_accessibility_get_voice_guidance_settings(firebolt_accessibility_handle_t handle, firebolt_accessibility_voice_guidance_settings_t* out);

uint64_t firebolt_accessibility_on_audio_description_changed(firebolt_accessibility_handle_t handle, firebolt_accessibility_on_audio_description_changed_callback_t callback, void* user_data);

uint64_t firebolt_accessibility_on_closed_captions_settings_changed(firebolt_accessibility_handle_t handle, firebolt_accessibility_on_closed_captions_settings_changed_callback_t callback, void* user_data);

uint64_t firebolt_accessibility_on_high_contrast_u_i_changed(firebolt_accessibility_handle_t handle, firebolt_accessibility_on_high_contrast_u_i_changed_callback_t callback, void* user_data);

uint64_t firebolt_accessibility_on_voice_guidance_settings_changed(firebolt_accessibility_handle_t handle, firebolt_accessibility_on_voice_guidance_settings_changed_callback_t callback, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_ACCESSIBILITY_H
