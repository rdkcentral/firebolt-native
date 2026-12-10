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

#ifndef FIREBOLT_C_SPEECHSYNTHESIS_H
#define FIREBOLT_C_SPEECHSYNTHESIS_H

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

// Model: Voice
typedef struct {
    const char* name;
    const char* lang;
    bool default;
} firebolt_speechsynthesis_voice_t;

// Event: onUtteranceEvent
typedef void (*firebolt_speechsynthesis_on_utterance_event_callback_t)(const firebolt_speechsynthesis_utterance_event_t* event_data, bool cancelled, void* user_data);

// Interface version: 9.0
#define FIREBOLT_SPEECHSYNTHESIS_VERSION 9.0

typedef void* firebolt_speechsynthesis_handle_t;

firebolt_speechsynthesis_handle_t firebolt_speechsynthesis_create(firebolt_client_handle_t client);
void firebolt_speechsynthesis_destroy(firebolt_speechsynthesis_handle_t handle);

firebolt_version_info_t* firebolt_speechsynthesis_get_version_info();

bool firebolt_speechsynthesis_voices(firebolt_speechsynthesis_handle_t handle, uint64_t* out);

bool firebolt_speechsynthesis_speak(firebolt_speechsynthesis_handle_t handle, uint64_t* out);

void firebolt_speechsynthesis_cancel(firebolt_speechsynthesis_handle_t handle);

void firebolt_speechsynthesis_pause(firebolt_speechsynthesis_handle_t handle);

void firebolt_speechsynthesis_resume(firebolt_speechsynthesis_handle_t handle);

uint64_t firebolt_speechsynthesis_on_utterance_event(firebolt_speechsynthesis_handle_t handle, firebolt_speechsynthesis_on_utterance_event_callback_t callback, void* user_data);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_SPEECHSYNTHESIS_H
