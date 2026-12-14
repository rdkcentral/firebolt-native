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

// Model: VideoResolution
typedef struct {
    uint64_t width;
    uint64_t height;
} firebolt_videooutput_video_resolution_t;

// Enum: HdcpType (string-based for ABI stability)
// Valid values:
//   - "hdcp1.4"
//   - "hdcp2.2"
//   - "none"
//   - "direct"
bool firebolt_videooutput_hdcp_type_is_valid(const char* value);

// Enum: CecState (string-based for ABI stability)
// Valid values:
//   - "active"
//   - "inactive"
//   - "unsupported"
bool firebolt_videooutput_cec_state_is_valid(const char* value);

// Enum: RefreshRate (string-based for ABI stability)
// Valid values:
//   - "0"
//   - "23.976"
//   - "24"
//   - "25"
//   - "29.97"
//   - "30"
//   - "50"
//   - "59.94"
//   - "60"
bool firebolt_videooutput_refresh_rate_is_valid(const char* value);

// Enum: ColorDepth (string-based for ABI stability)
// Valid values:
//   - "0"
//   - "8"
//   - "10"
//   - "12"
bool firebolt_videooutput_color_depth_is_valid(const char* value);

// Enum: ColorFormat (string-based for ABI stability)
// Valid values:
//   - "ycbcr420"
//   - "ycbcr422"
//   - "ycbcr444"
//   - "rgb444"
//   - "none"
bool firebolt_videooutput_color_format_is_valid(const char* value);

// Enum: Colorimetry (string-based for ABI stability)
// Valid values:
//   - "bt2020rgb"
//   - "bt2020ycc"
//   - "bt709"
//   - "oprgb"
//   - "none"
bool firebolt_videooutput_colorimetry_is_valid(const char* value);

// Enum: DynamicRange (string-based for ABI stability)
// Valid values:
//   - "hdr10"
//   - "hdr10plus"
//   - "dolbyVision"
//   - "hlg"
//   - "sdr"
//   - "none"
bool firebolt_videooutput_dynamic_range_is_valid(const char* value);

// Enum: QuantizationRange (string-based for ABI stability)
// Valid values:
//   - "limited"
//   - "full"
//   - "none"
bool firebolt_videooutput_quantization_range_is_valid(const char* value);

// Enum: FollowSourceFrameRate (string-based for ABI stability)
// Valid values:
//   - "disabled"
//   - "manual"
//   - "auto"
bool firebolt_videooutput_follow_source_frame_rate_is_valid(const char* value);

// Interface version: 9.0
#define FIREBOLT_VIDEOOUTPUT_VERSION 9.0

typedef void* firebolt_videooutput_handle_t;

firebolt_videooutput_handle_t firebolt_videooutput_create(firebolt_client_handle_t client);
void firebolt_videooutput_destroy(firebolt_videooutput_handle_t handle);

firebolt_version_info_t* firebolt_videooutput_get_version_info();

void firebolt_videooutput_get_resolution(firebolt_videooutput_handle_t handle, firebolt_videooutput_video_resolution_t* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_videooutput_get_hdcp(firebolt_videooutput_handle_t handle, const char** result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_videooutput_get_cec_state(firebolt_videooutput_handle_t handle, const char** result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_videooutput_get_refresh_rate(firebolt_videooutput_handle_t handle, const char** result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_videooutput_get_color_depth(firebolt_videooutput_handle_t handle, const char** result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_videooutput_get_color_format(firebolt_videooutput_handle_t handle, const char** result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_videooutput_get_colorimetry(firebolt_videooutput_handle_t handle, const char** result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_videooutput_get_dynamic_range(firebolt_videooutput_handle_t handle, const char** result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_videooutput_get_quantization_range(firebolt_videooutput_handle_t handle, const char** result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

void firebolt_videooutput_get_follow_source_frame_rate(firebolt_videooutput_handle_t handle, const char** result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

firebolt_subscription_handle_t firebolt_videooutput_on_resolution_changed(firebolt_videooutput_handle_t handle, firebolt_videooutput_video_resolution_t* event_storage, firebolt_event_callback_t callback, void* user_data);

firebolt_subscription_handle_t firebolt_videooutput_on_hdcp_changed(firebolt_videooutput_handle_t handle, const char** event_storage, firebolt_event_callback_t callback, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_VIDEOOUTPUT_H
