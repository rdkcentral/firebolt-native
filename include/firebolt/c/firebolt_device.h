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

#ifndef FIREBOLT_C_DEVICE_H
#define FIREBOLT_C_DEVICE_H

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

// Model: HdrCapabilities
typedef struct {
    bool hdr10;
    bool hdr10Plus;
    bool dolbyVision;
    bool hlg;
} firebolt_device_hdr_capabilities_t;

// Event: onNameChanged
typedef void (*firebolt_device_on_name_changed_callback_t)(const char* event_data, bool cancelled, void* user_data);

// Event: onHdrChanged
typedef void (*firebolt_device_on_hdr_changed_callback_t)(const firebolt_device_hdr_capabilities_t* event_data, bool cancelled, void* user_data);

// Event: onDolbyAtmosExperienceAvailableChanged
typedef void (*firebolt_device_on_dolby_atmos_experience_available_changed_callback_t)(bool event_data, bool cancelled, void* user_data);

// Interface version: 9.0
#define FIREBOLT_DEVICE_VERSION 9.0

typedef void* firebolt_device_handle_t;

firebolt_device_handle_t firebolt_device_create(firebolt_client_handle_t client);
void firebolt_device_destroy(firebolt_device_handle_t handle);

firebolt_version_info_t* firebolt_device_get_version_info();

bool firebolt_device_uid(firebolt_device_handle_t handle, const char** out);

bool firebolt_device_device_class(firebolt_device_handle_t handle, firebolt_device_device_class_t* out);

bool firebolt_device_uptime(firebolt_device_handle_t handle, double* out);

bool firebolt_device_brand_name(firebolt_device_handle_t handle, const char** out);

bool firebolt_device_model_id(firebolt_device_handle_t handle, const char** out);

bool firebolt_device_os_name(firebolt_device_handle_t handle, const char** out);

bool firebolt_device_os_version(firebolt_device_handle_t handle, const char** out);

bool firebolt_device_firmware(firebolt_device_handle_t handle, const char** out);

bool firebolt_device_time_in_active_state(firebolt_device_handle_t handle, uint64_t* out);

bool firebolt_device_chipset_id(firebolt_device_handle_t handle, const char** out);

bool firebolt_device_manufacturer(firebolt_device_handle_t handle, const char** out);

bool firebolt_device_get_hdr(firebolt_device_handle_t handle, firebolt_device_hdr_capabilities_t* out);

bool firebolt_device_get_dolby_atmos_experience_available(firebolt_device_handle_t handle, bool* out);

bool firebolt_device_get_name(firebolt_device_handle_t handle, const char** out);

uint64_t firebolt_device_on_name_changed(firebolt_device_handle_t handle, firebolt_device_on_name_changed_callback_t callback, void* user_data);

uint64_t firebolt_device_on_hdr_changed(firebolt_device_handle_t handle, firebolt_device_on_hdr_changed_callback_t callback, void* user_data);

uint64_t firebolt_device_on_dolby_atmos_experience_available_changed(firebolt_device_handle_t handle, firebolt_device_on_dolby_atmos_experience_available_changed_callback_t callback, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_DEVICE_H
