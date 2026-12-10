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

#ifndef FIREBOLT_C_VIDEOOUTPUT_H
#define FIREBOLT_C_VIDEOOUTPUT_H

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

// Model: VideoResolution
typedef struct {
    uint64_t width;
    uint64_t height;
} firebolt_videooutput_video_resolution_t;

// Event: onResolutionChanged
typedef void (*firebolt_videooutput_on_resolution_changed_callback_t)(const firebolt_videooutput_video_resolution_t* event_data, bool cancelled, void* user_data);

// Event: onHdcpChanged
typedef void (*firebolt_videooutput_on_hdcp_changed_callback_t)(const firebolt_videooutput_hdcp_type_t* event_data, bool cancelled, void* user_data);

// Interface version: 9.0
#define FIREBOLT_VIDEOOUTPUT_VERSION 9.0

typedef void* firebolt_videooutput_handle_t;

firebolt_videooutput_handle_t firebolt_videooutput_create(firebolt_client_handle_t client);
void firebolt_videooutput_destroy(firebolt_videooutput_handle_t handle);

firebolt_version_info_t* firebolt_videooutput_get_version_info();

bool firebolt_videooutput_get_resolution(firebolt_videooutput_handle_t handle, firebolt_videooutput_video_resolution_t* out);

bool firebolt_videooutput_get_hdcp(firebolt_videooutput_handle_t handle, firebolt_videooutput_hdcp_type_t* out);

bool firebolt_videooutput_get_cec_state(firebolt_videooutput_handle_t handle, firebolt_videooutput_cec_state_t* out);

bool firebolt_videooutput_get_refresh_rate(firebolt_videooutput_handle_t handle, firebolt_videooutput_refresh_rate_t* out);

bool firebolt_videooutput_get_color_depth(firebolt_videooutput_handle_t handle, firebolt_videooutput_color_depth_t* out);

bool firebolt_videooutput_get_color_format(firebolt_videooutput_handle_t handle, firebolt_videooutput_color_format_t* out);

bool firebolt_videooutput_get_colorimetry(firebolt_videooutput_handle_t handle, firebolt_videooutput_colorimetry_t* out);

bool firebolt_videooutput_get_dynamic_range(firebolt_videooutput_handle_t handle, firebolt_videooutput_dynamic_range_t* out);

bool firebolt_videooutput_get_quantization_range(firebolt_videooutput_handle_t handle, firebolt_videooutput_quantization_range_t* out);

bool firebolt_videooutput_get_follow_source_frame_rate(firebolt_videooutput_handle_t handle, firebolt_videooutput_follow_source_frame_rate_t* out);

uint64_t firebolt_videooutput_on_resolution_changed(firebolt_videooutput_handle_t handle, firebolt_videooutput_on_resolution_changed_callback_t callback, void* user_data);

uint64_t firebolt_videooutput_on_hdcp_changed(firebolt_videooutput_handle_t handle, firebolt_videooutput_on_hdcp_changed_callback_t callback, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_VIDEOOUTPUT_H
