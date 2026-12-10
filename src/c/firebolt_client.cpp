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

#include "firebolt/c/firebolt_client.h"
#include "firebolt/c/FireboltTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/IFireboltTextTransport.h"
#include <unordered_map>
#include <memory>

// ============================================================================
// Handle Management
// ============================================================================

namespace {
    // Global handle maps (simple implementation, can upgrade to thread-local later)
    static std::unordered_map<firebolt_client_handle_t, firebolt::core::FireboltClient*> g_clientMap;
    static std::unordered_map<firebolt_text_transport_handle_t, firebolt::IFireboltTextTransport*> g_textTransportMap;
    static std::unordered_map<firebolt_buffer_transport_handle_t, firebolt::IFireboltBufferTransport*> g_bufferTransportMap;
    
    static uint64_t g_nextHandle = 1;
}

// ============================================================================
// Client Lifecycle
// ============================================================================

extern "C" {

firebolt_client_handle_t firebolt_client_create(firebolt_text_transport_handle_t transport_handle) {
    auto it = g_textTransportMap.find(transport_handle);
    if (it == g_textTransportMap.end()) {
        return nullptr;
    }
    
    // Create shared_ptr from raw pointer (no-op deleter since transport is managed separately)
    auto shared_transport = std::shared_ptr<firebolt::IFireboltTextTransport>(it->second, [](firebolt::IFireboltTextTransport*){});
    
    auto* client = new firebolt::core::FireboltClient(shared_transport);
    firebolt_client_handle_t handle = reinterpret_cast<firebolt_client_handle_t>(g_nextHandle++);
    g_clientMap[handle] = client;
    
    return handle;
}

void firebolt_client_destroy(firebolt_client_handle_t handle) {
    auto it = g_clientMap.find(handle);
    if (it != g_clientMap.end()) {
        delete it->second;
        g_clientMap.erase(it);
    }
}

void firebolt_client_shutdown(firebolt_client_handle_t handle) {
    auto it = g_clientMap.find(handle);
    if (it != g_clientMap.end()) {
        it->second->shutdown();
    }
}

// ============================================================================
// Request/Response
// ============================================================================

firebolt_operation_handle_t firebolt_client_send(
    firebolt_client_handle_t handle,
    const char* method,
    const char* params_json) {
    
    auto it = g_clientMap.find(handle);
    if (it == g_clientMap.end()) {
        return nullptr;
    }
    
    auto* client = it->second;
    firebolt::common::FireboltObject params;
    if (params_json) {
        params.fromString(params_json);
    }
    
    // Create operation wrapper (simplified - in reality this would need proper handle management)
    auto op = client->Send<uint64_t>(method, params);
    firebolt_operation_handle_t op_handle = reinterpret_cast<firebolt_operation_handle_t>(g_nextHandle++);
    
    // Note: In full implementation, we'd need to map operation handles to FireboltOperation objects
    // This is a placeholder for the initial implementation
    
    return op_handle;
}

uint64_t firebolt_operation_get(firebolt_operation_handle_t handle, uint32_t timeout_ms) {
    // Placeholder - in full implementation, this would:
    // 1. Look up the operation from handle map
    // 2. Call Get() with timeout
    // 3. Return the result handle
    
    // For now, return 0 to indicate failure/not implemented
    return 0;
}

void firebolt_operation_then(
    firebolt_operation_handle_t handle,
    firebolt_operation_callback_t callback,
    void* user_data) {
    // Placeholder implementation
}

bool firebolt_operation_cancel(firebolt_operation_handle_t handle) {
    // Placeholder implementation
    return false;
}

void firebolt_operation_destroy(firebolt_operation_handle_t handle) {
    // Placeholder - would remove from handle map
}

// ============================================================================
// Event Subscription
// ============================================================================

firebolt_subscription_handle_t firebolt_client_subscribe(
    firebolt_client_handle_t handle,
    const char* event,
    firebolt_event_callback_t callback,
    void* user_data) {
    // Placeholder implementation
    return nullptr;
}

void firebolt_subscription_unsubscribe(firebolt_subscription_handle_t handle) {
    // Placeholder implementation
}

void firebolt_subscription_destroy(firebolt_subscription_handle_t handle) {
    // Placeholder implementation
}

// ============================================================================
// Interface Access
// ============================================================================

uint64_t firebolt_client_get_interface(
    firebolt_client_handle_t handle,
    const char* interface_name) {
    // Placeholder implementation
    return 0;
}

} // extern "C"
