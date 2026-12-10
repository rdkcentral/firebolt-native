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



// Interface version: 9.0
#define FIREBOLT_METRICS_VERSION 9.0

typedef void* firebolt_metrics_handle_t;

firebolt_metrics_handle_t firebolt_metrics_create(firebolt_client_handle_t client);
void firebolt_metrics_destroy(firebolt_metrics_handle_t handle);

firebolt_version_info_t* firebolt_metrics_get_version_info();

void firebolt_metrics_ready(firebolt_metrics_handle_t handle);

void firebolt_metrics_sign_in(firebolt_metrics_handle_t handle);

void firebolt_metrics_sign_out(firebolt_metrics_handle_t handle);

void firebolt_metrics_start_content(firebolt_metrics_handle_t handle);

void firebolt_metrics_stop_content(firebolt_metrics_handle_t handle);

void firebolt_metrics_page(firebolt_metrics_handle_t handle);

void firebolt_metrics_error(firebolt_metrics_handle_t handle);

void firebolt_metrics_media_load_start(firebolt_metrics_handle_t handle);

void firebolt_metrics_media_play(firebolt_metrics_handle_t handle);

void firebolt_metrics_media_playing(firebolt_metrics_handle_t handle);

void firebolt_metrics_media_pause(firebolt_metrics_handle_t handle);

void firebolt_metrics_media_waiting(firebolt_metrics_handle_t handle);

void firebolt_metrics_media_seeking(firebolt_metrics_handle_t handle);

void firebolt_metrics_media_seeked(firebolt_metrics_handle_t handle);

void firebolt_metrics_media_rate_changed(firebolt_metrics_handle_t handle);

void firebolt_metrics_media_rendition_changed(firebolt_metrics_handle_t handle);

void firebolt_metrics_media_ended(firebolt_metrics_handle_t handle);

void firebolt_metrics_event(firebolt_metrics_handle_t handle);

void firebolt_metrics_app_info(firebolt_metrics_handle_t handle);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_METRICS_H
