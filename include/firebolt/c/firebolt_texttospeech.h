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

// Event: onWillSpeak
typedef void (*firebolt_texttospeech_on_will_speak_callback_t)(uint64_t event_data, bool cancelled, void* user_data);

// Event: onSpeechStart
typedef void (*firebolt_texttospeech_on_speech_start_callback_t)(uint64_t event_data, bool cancelled, void* user_data);

// Event: onSpeechPause
typedef void (*firebolt_texttospeech_on_speech_pause_callback_t)(uint64_t event_data, bool cancelled, void* user_data);

// Event: onSpeechResume
typedef void (*firebolt_texttospeech_on_speech_resume_callback_t)(uint64_t event_data, bool cancelled, void* user_data);

// Event: onSpeechComplete
typedef void (*firebolt_texttospeech_on_speech_complete_callback_t)(uint64_t event_data, bool cancelled, void* user_data);

// Event: onSpeechInterrupted
typedef void (*firebolt_texttospeech_on_speech_interrupted_callback_t)(uint64_t event_data, bool cancelled, void* user_data);

// Event: onNetworkError
typedef void (*firebolt_texttospeech_on_network_error_callback_t)(uint64_t event_data, bool cancelled, void* user_data);

// Event: onPlaybackError
typedef void (*firebolt_texttospeech_on_playback_error_callback_t)(uint64_t event_data, bool cancelled, void* user_data);

// Interface version: 9.0
#define FIREBOLT_TEXTTOSPEECH_VERSION 9.0

typedef void* firebolt_texttospeech_handle_t;

firebolt_texttospeech_handle_t firebolt_texttospeech_create(firebolt_client_handle_t client);
void firebolt_texttospeech_destroy(firebolt_texttospeech_handle_t handle);

firebolt_version_info_t* firebolt_texttospeech_get_version_info();

bool firebolt_texttospeech_speak(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_speak_result_t* out);

bool firebolt_texttospeech_pause(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_status_result_t* out);

bool firebolt_texttospeech_resume(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_status_result_t* out);

bool firebolt_texttospeech_cancel(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_status_result_t* out);

bool firebolt_texttospeech_get_speech_state(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_speech_state_result_t* out);

bool firebolt_texttospeech_list_voices(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_voices_result_t* out);

uint64_t firebolt_texttospeech_on_will_speak(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_on_will_speak_callback_t callback, void* user_data);

uint64_t firebolt_texttospeech_on_speech_start(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_on_speech_start_callback_t callback, void* user_data);

uint64_t firebolt_texttospeech_on_speech_pause(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_on_speech_pause_callback_t callback, void* user_data);

uint64_t firebolt_texttospeech_on_speech_resume(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_on_speech_resume_callback_t callback, void* user_data);

uint64_t firebolt_texttospeech_on_speech_complete(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_on_speech_complete_callback_t callback, void* user_data);

uint64_t firebolt_texttospeech_on_speech_interrupted(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_on_speech_interrupted_callback_t callback, void* user_data);

uint64_t firebolt_texttospeech_on_network_error(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_on_network_error_callback_t callback, void* user_data);

uint64_t firebolt_texttospeech_on_playback_error(firebolt_texttospeech_handle_t handle, firebolt_texttospeech_on_playback_error_callback_t callback, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_TEXTTOSPEECH_H
