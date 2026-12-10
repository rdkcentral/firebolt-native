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

#ifndef FIREBOLT_C_LOCALIZATION_H
#define FIREBOLT_C_LOCALIZATION_H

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


// Event: onCountryChanged
typedef void (*firebolt_localization_on_country_changed_callback_t)(const char* event_data, bool cancelled, void* user_data);

// Event: onPreferredAudioLanguagesChanged
typedef void (*firebolt_localization_on_preferred_audio_languages_changed_callback_t)(uint64_t event_data, bool cancelled, void* user_data);

// Event: onPresentationLanguageChanged
typedef void (*firebolt_localization_on_presentation_language_changed_callback_t)(const char* event_data, bool cancelled, void* user_data);

// Event: onTimeZoneChanged
typedef void (*firebolt_localization_on_time_zone_changed_callback_t)(const char* event_data, bool cancelled, void* user_data);

// Interface version: 9.0
#define FIREBOLT_LOCALIZATION_VERSION 9.0

typedef void* firebolt_localization_handle_t;

firebolt_localization_handle_t firebolt_localization_create(firebolt_client_handle_t client);
void firebolt_localization_destroy(firebolt_localization_handle_t handle);

firebolt_version_info_t* firebolt_localization_get_version_info();

bool firebolt_localization_get_country(firebolt_localization_handle_t handle, const char** out);

bool firebolt_localization_get_preferred_audio_languages(firebolt_localization_handle_t handle, uint64_t* out);

bool firebolt_localization_get_presentation_language(firebolt_localization_handle_t handle, const char** out);

bool firebolt_localization_get_time_zone(firebolt_localization_handle_t handle, const char** out);

uint64_t firebolt_localization_on_country_changed(firebolt_localization_handle_t handle, firebolt_localization_on_country_changed_callback_t callback, void* user_data);

uint64_t firebolt_localization_on_preferred_audio_languages_changed(firebolt_localization_handle_t handle, firebolt_localization_on_preferred_audio_languages_changed_callback_t callback, void* user_data);

uint64_t firebolt_localization_on_presentation_language_changed(firebolt_localization_handle_t handle, firebolt_localization_on_presentation_language_changed_callback_t callback, void* user_data);

uint64_t firebolt_localization_on_time_zone_changed(firebolt_localization_handle_t handle, firebolt_localization_on_time_zone_changed_callback_t callback, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_LOCALIZATION_H
