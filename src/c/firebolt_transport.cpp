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

#include "firebolt/c/firebolt_transport.h"
#include "firebolt/IFireboltTextTransport.h"
#include "firebolt/IFireboltBufferTransport.h"
#include <unordered_map>

namespace {
    static std::unordered_map<firebolt_text_transport_handle_t, firebolt::IFireboltTextTransport*> g_textTransportMap;
    static std::unordered_map<firebolt_buffer_transport_handle_t, firebolt::IFireboltBufferTransport*> g_bufferTransportMap;
    static uint64_t g_nextHandle = 1;
}

extern "C" {

// ============================================================================
// Text Transport
// ============================================================================

firebolt_text_transport_handle_t firebolt_text_transport_create(void) {
    // Placeholder - would create actual transport implementation
    // For now return a placeholder handle
    return reinterpret_cast<firebolt_text_transport_handle_t>(g_nextHandle++);
}

void firebolt_text_transport_destroy(firebolt_text_transport_handle_t handle) {
    auto it = g_textTransportMap.find(handle);
    if (it != g_textTransportMap.end()) {
        delete it->second;
        g_textTransportMap.erase(it);
    }
}

bool firebolt_text_transport_open(firebolt_text_transport_handle_t handle) {
    auto it = g_textTransportMap.find(handle);
    if (it == g_textTransportMap.end()) {
        return false;
    }
    return it->second->open();
}

bool firebolt_text_transport_is_connected(firebolt_text_transport_handle_t handle) {
    auto it = g_textTransportMap.find(handle);
    if (it == g_textTransportMap.end()) {
        return false;
    }
    return it->second->isConnected();
}

bool firebolt_text_transport_send(firebolt_text_transport_handle_t handle, const char* message) {
    auto it = g_textTransportMap.find(handle);
    if (it == g_textTransportMap.end()) {
        return false;
    }
    return it->second->send(message);
}

void firebolt_text_transport_disconnect(firebolt_text_transport_handle_t handle) {
    auto it = g_textTransportMap.find(handle);
    if (it != g_textTransportMap.end()) {
        it->second->disconnect();
    }
}

void firebolt_text_transport_on_connection_status_changed(
    firebolt_text_transport_handle_t handle,
    firebolt_text_connection_status_callback_t callback,
    void* user_data) {
    // Placeholder - would wrap the C++ callback with the C callback
}

void firebolt_text_transport_on_message_received(
    firebolt_text_transport_handle_t handle,
    firebolt_text_message_callback_t callback,
    void* user_data) {
    // Placeholder - would wrap the C++ callback with the C callback
}

// ============================================================================
// Buffer Transport
// ============================================================================

firebolt_buffer_transport_handle_t firebolt_buffer_transport_create(void) {
    // Placeholder - would create actual transport implementation
    return reinterpret_cast<firebolt_buffer_transport_handle_t>(g_nextHandle++);
}

void firebolt_buffer_transport_destroy(firebolt_buffer_transport_handle_t handle) {
    auto it = g_bufferTransportMap.find(handle);
    if (it != g_bufferTransportMap.end()) {
        delete it->second;
        g_bufferTransportMap.erase(it);
    }
}

bool firebolt_buffer_transport_open(firebolt_buffer_transport_handle_t handle) {
    auto it = g_bufferTransportMap.find(handle);
    if (it == g_bufferTransportMap.end()) {
        return false;
    }
    return it->second->open();
}

bool firebolt_buffer_transport_is_connected(firebolt_buffer_transport_handle_t handle) {
    auto it = g_bufferTransportMap.find(handle);
    if (it == g_bufferTransportMap.end()) {
        return false;
    }
    return it->second->isConnected();
}

bool firebolt_buffer_transport_send(
    firebolt_buffer_transport_handle_t handle,
    const uint8_t* data,
    size_t length) {
    auto it = g_bufferTransportMap.find(handle);
    if (it == g_bufferTransportMap.end()) {
        return false;
    }
    
    std::vector<uint8_t> buffer(data, data + length);
    return it->second->send(buffer);
}

void firebolt_buffer_transport_disconnect(firebolt_buffer_transport_handle_t handle) {
    auto it = g_bufferTransportMap.find(handle);
    if (it != g_bufferTransportMap.end()) {
        it->second->disconnect();
    }
}

void firebolt_buffer_transport_on_connection_status_changed(
    firebolt_buffer_transport_handle_t handle,
    firebolt_buffer_connection_status_callback_t callback,
    void* user_data) {
    // Placeholder - would wrap the C++ callback with the C callback
}

void firebolt_buffer_transport_on_message_received(
    firebolt_buffer_transport_handle_t handle,
    firebolt_buffer_message_callback_t callback,
    void* user_data) {
    // Placeholder - would wrap the C++ callback with the C callback
}

} // extern "C"
