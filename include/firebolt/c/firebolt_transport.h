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

#ifndef FIREBOLT_C_TRANSPORT_H
#define FIREBOLT_C_TRANSPORT_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Text Transport (JSON-RPC over WebSocket)
// ============================================================================

typedef void* firebolt_text_transport_handle_t;

typedef void (*firebolt_text_connection_status_callback_t)(bool connected, const char* error_info, void* user_data);
typedef void (*firebolt_text_message_callback_t)(const char* message, void* user_data);

firebolt_text_transport_handle_t firebolt_text_transport_create(void);
void firebolt_text_transport_destroy(firebolt_text_transport_handle_t handle);

bool firebolt_text_transport_open(firebolt_text_transport_handle_t handle);
bool firebolt_text_transport_is_connected(firebolt_text_transport_handle_t handle);
bool firebolt_text_transport_send(firebolt_text_transport_handle_t handle, const char* message);
void firebolt_text_transport_disconnect(firebolt_text_transport_handle_t handle);

void firebolt_text_transport_on_connection_status_changed(
    firebolt_text_transport_handle_t handle,
    firebolt_text_connection_status_callback_t callback,
    void* user_data);

void firebolt_text_transport_on_message_received(
    firebolt_text_transport_handle_t handle,
    firebolt_text_message_callback_t callback,
    void* user_data);

// ============================================================================
// Buffer Transport (Protobuf over UDS)
// ============================================================================

typedef void* firebolt_buffer_transport_handle_t;

typedef void (*firebolt_buffer_connection_status_callback_t)(bool connected, const char* error_info, void* user_data);
typedef void (*firebolt_buffer_message_callback_t)(const uint8_t* data, size_t length, void* user_data);

firebolt_buffer_transport_handle_t firebolt_buffer_transport_create(void);
void firebolt_buffer_transport_destroy(firebolt_buffer_transport_handle_t handle);

bool firebolt_buffer_transport_open(firebolt_buffer_transport_handle_t handle);
bool firebolt_buffer_transport_is_connected(firebolt_buffer_transport_handle_t handle);
bool firebolt_buffer_transport_send(
    firebolt_buffer_transport_handle_t handle,
    const uint8_t* data,
    size_t length);
void firebolt_buffer_transport_disconnect(firebolt_buffer_transport_handle_t handle);

void firebolt_buffer_transport_on_connection_status_changed(
    firebolt_buffer_transport_handle_t handle,
    firebolt_buffer_connection_status_callback_t callback,
    void* user_data);

void firebolt_buffer_transport_on_message_received(
    firebolt_buffer_transport_handle_t handle,
    firebolt_buffer_message_callback_t callback,
    void* user_data);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_TRANSPORT_H
