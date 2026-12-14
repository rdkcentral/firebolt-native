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

#ifndef FIREBOLT_C_TEXTTOSPEECH_H
#define FIREBOLT_C_TEXTTOSPEECH_H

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

// Enum: TtsStatus (string-based for ABI stability)
// Valid values:
//   - "0"
//   - "1"
//   - "2"
//   - "3"
bool firebolt_texttospeech_tts_status_is_valid(const char* value);

// Enum: SpeechState (string-based for ABI stability)
// Valid values:
//   - "SPEECH_PENDING"
//   - "SPEECH_IN_PROGRESS"
//   - "SPEECH_PAUSED"
//   - "SPEECH_NOT_FOUND"
bool firebolt_texttospeech_speech_state_is_valid(const char* value);

// Model: SpeakResult
typedef struct {
    uint64_t speechid;
    uint64_t status;
    bool success;
} firebolt_texttospeech_speak_result_t;

// Model: StatusResult
typedef struct {
    uint64_t status;
    bool success;
} firebolt_texttospeech_status_result_t;

// Model: SpeechStateResult
typedef struct {
    uint64_t speechstate;
    uint64_t status;
    bool success;
} firebolt_texttospeech_speech_state_result_t;

// Model: VoicesResult
typedef struct {
    const char* voices;  // Array as string (comma-separated or JSON)
    uint64_t status;
    bool success;
} firebolt_texttospeech_voices_result_t;

// Interface version: 9.0
#define FIREBOLT_TEXTTOSPEECH_VERSION 9.0

typedef void* firebolt_texttospeech_handle_t;

firebolt_texttospeech_handle_t firebolt_texttospeech_create(firebolt_client_handle_t client);
void firebolt_texttospeech_destroy(firebolt_texttospeech_handle_t handle);

firebolt_version_info_t* firebolt_texttospeech_get_version_info();

// Parameters for speak
typedef struct {
    const char* text;
} firebolt_texttospeech_speak_params_t;

void firebolt_texttospeech_speak(firebolt_texttospeech_handle_t handle, const firebolt_texttospeech_speak_params_t* params, firebolt_texttospeech_speak_result_t* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for pause
typedef struct {
    uint64_t speechid;
} firebolt_texttospeech_pause_params_t;

void firebolt_texttospeech_pause(firebolt_texttospeech_handle_t handle, const firebolt_texttospeech_pause_params_t* params, firebolt_texttospeech_status_result_t* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for resume
typedef struct {
    uint64_t speechid;
} firebolt_texttospeech_resume_params_t;

void firebolt_texttospeech_resume(firebolt_texttospeech_handle_t handle, const firebolt_texttospeech_resume_params_t* params, firebolt_texttospeech_status_result_t* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for cancel
typedef struct {
    uint64_t speechid;
} firebolt_texttospeech_cancel_params_t;

void firebolt_texttospeech_cancel(firebolt_texttospeech_handle_t handle, const firebolt_texttospeech_cancel_params_t* params, firebolt_texttospeech_status_result_t* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for getSpeechState
typedef struct {
    uint64_t speechid;
} firebolt_texttospeech_get_speech_state_params_t;

void firebolt_texttospeech_get_speech_state(firebolt_texttospeech_handle_t handle, const firebolt_texttospeech_get_speech_state_params_t* params, firebolt_texttospeech_speech_state_result_t* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

// Parameters for listVoices
typedef struct {
    const char* language;
} firebolt_texttospeech_list_voices_params_t;

void firebolt_texttospeech_list_voices(firebolt_texttospeech_handle_t handle, const firebolt_texttospeech_list_voices_params_t* params, firebolt_texttospeech_voices_result_t* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);

firebolt_subscription_handle_t firebolt_texttospeech_on_will_speak(firebolt_texttospeech_handle_t handle, uint64_t* event_storage, firebolt_event_callback_t callback, void* user_data);

firebolt_subscription_handle_t firebolt_texttospeech_on_speech_start(firebolt_texttospeech_handle_t handle, uint64_t* event_storage, firebolt_event_callback_t callback, void* user_data);

firebolt_subscription_handle_t firebolt_texttospeech_on_speech_pause(firebolt_texttospeech_handle_t handle, uint64_t* event_storage, firebolt_event_callback_t callback, void* user_data);

firebolt_subscription_handle_t firebolt_texttospeech_on_speech_resume(firebolt_texttospeech_handle_t handle, uint64_t* event_storage, firebolt_event_callback_t callback, void* user_data);

firebolt_subscription_handle_t firebolt_texttospeech_on_speech_complete(firebolt_texttospeech_handle_t handle, uint64_t* event_storage, firebolt_event_callback_t callback, void* user_data);

firebolt_subscription_handle_t firebolt_texttospeech_on_speech_interrupted(firebolt_texttospeech_handle_t handle, uint64_t* event_storage, firebolt_event_callback_t callback, void* user_data);

firebolt_subscription_handle_t firebolt_texttospeech_on_network_error(firebolt_texttospeech_handle_t handle, uint64_t* event_storage, firebolt_event_callback_t callback, void* user_data);

firebolt_subscription_handle_t firebolt_texttospeech_on_playback_error(firebolt_texttospeech_handle_t handle, uint64_t* event_storage, firebolt_event_callback_t callback, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_TEXTTOSPEECH_H
