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

#include "firebolt/c/firebolt_device.h"
#include "firebolt/c/firebolt_client.h"
#include "firebolt/core/Device.h"
#include "firebolt/core/FireboltClient.h"
#include <unordered_map>
#include <memory>
#include <cstring>
#include <mutex>

// Forward declaration of accessor from firebolt_client.cpp
namespace firebolt {
namespace c {
namespace internal {
    firebolt::core::FireboltClient* get_client(firebolt_client_handle_t handle);
}}
}

// ============================================================================
// Handle Management
// ============================================================================

namespace {
    // Global handle maps for device
    static std::unordered_map<firebolt_device_handle_t, void*> g_interfaceMap;
    static std::mutex g_deviceMutex;
    static uint64_t g_nextHandle = 1;
    
    // Static storage for version info
    // Version 9.0.0 packed as (9 << 16 | 0 << 8 | 0) = 589824
    static firebolt_version_info_t g_version_info = {
        589824,  // Packed semver
        nullptr  // No feature flags
    };
}

// ============================================================================
// C API Implementations
// ============================================================================

extern "C" {

// ============================================================================
// Lifecycle
// ============================================================================

firebolt_device_handle_t firebolt_device_create(firebolt_client_handle_t client)
{
    std::lock_guard<std::mutex> lock(g_deviceMutex);
    
    auto* cpp_client = firebolt::c::internal::get_client(client);
    if (!cpp_client) {
        return nullptr;
    }
    
    auto& device = cpp_client->GetInterface<firebolt::core::device::Device>();
    
    firebolt_device_handle_t handle = reinterpret_cast<firebolt_device_handle_t>(g_nextHandle++);
    g_interfaceMap[handle] = &device;
    
    return handle;
}

void firebolt_device_destroy(firebolt_device_handle_t handle)
{
    std::lock_guard<std::mutex> lock(g_deviceMutex);
    
    auto it = g_interfaceMap.find(handle);
    if (it != g_interfaceMap.end()) {
        g_interfaceMap.erase(it);
    }
}

firebolt_version_info_t* firebolt_device_get_version_info()
{
    return &g_version_info;
}



// Method: firebolt_device_uptime (async with callback)
void firebolt_device_uptime(
    firebolt_device_handle_t handle,
    double* result_storage,
    firebolt_callback_t callback,
    void* user_data,
    uint32_t timeout_ms)
{
    std::lock_guard<std::mutex> lock(g_deviceMutex);
    
    auto it = g_interfaceMap.find(handle);
    if (it == g_interfaceMap.end()) {
        firebolt_error_t error = {-1, ""};
        strncpy(error.message, "Invalid handle", sizeof(error.message) - 1);
        callback(result_storage, &error, user_data);
        return;
    }
    
    auto* interface = static_cast<firebolt::core::device::Device*>(it->second);
    
    // MANUAL REVIEW: Async operation handling
    // Call the C++ async method and attach callback
    // The operation needs to be properly awaited and the result converted
    (void)timeout_ms;  // Suppress unused warning
    firebolt_error_t error = {0, ""};
    strncpy(error.message, "Not implemented - async operation", sizeof(error.message) - 1);
    error.code = -2;
    
    callback(result_storage, &error, user_data);
}



// Method: firebolt_device_time_in_active_state (async with callback)
void firebolt_device_time_in_active_state(
    firebolt_device_handle_t handle,
    uint64_t* result_storage,
    firebolt_callback_t callback,
    void* user_data,
    uint32_t timeout_ms)
{
    std::lock_guard<std::mutex> lock(g_deviceMutex);
    
    auto it = g_interfaceMap.find(handle);
    if (it == g_interfaceMap.end()) {
        firebolt_error_t error = {-1, ""};
        strncpy(error.message, "Invalid handle", sizeof(error.message) - 1);
        callback(result_storage, &error, user_data);
        return;
    }
    
    auto* interface = static_cast<firebolt::core::device::Device*>(it->second);
    
    // MANUAL REVIEW: Async operation handling
    // Call the C++ async method and attach callback
    // The operation needs to be properly awaited and the result converted
    (void)timeout_ms;  // Suppress unused warning
    firebolt_error_t error = {0, ""};
    strncpy(error.message, "Not implemented - async operation", sizeof(error.message) - 1);
    error.code = -2;
    
    callback(result_storage, &error, user_data);
}



// Method: firebolt_device_get_hdr (async with callback)
void firebolt_device_get_hdr(
    firebolt_device_handle_t handle,
    firebolt_device_hdr_capabilities_t* result_storage,
    firebolt_callback_t callback,
    void* user_data,
    uint32_t timeout_ms)
{
    std::lock_guard<std::mutex> lock(g_deviceMutex);
    
    auto it = g_interfaceMap.find(handle);
    if (it == g_interfaceMap.end()) {
        firebolt_error_t error = {-1, ""};
        strncpy(error.message, "Invalid handle", sizeof(error.message) - 1);
        callback(result_storage, &error, user_data);
        return;
    }
    
    auto* interface = static_cast<firebolt::core::device::Device*>(it->second);
    
    // MANUAL REVIEW: Async operation handling
    // Call the C++ async method and attach callback
    // The operation needs to be properly awaited and the result converted
    (void)timeout_ms;  // Suppress unused warning
    firebolt_error_t error = {0, ""};
    strncpy(error.message, "Not implemented - async operation", sizeof(error.message) - 1);
    error.code = -2;
    
    callback(result_storage, &error, user_data);
}



// Method: firebolt_device_get_dolby_atmos_experience_available (async with callback)
void firebolt_device_get_dolby_atmos_experience_available(
    firebolt_device_handle_t handle,
    bool* result_storage,
    firebolt_callback_t callback,
    void* user_data,
    uint32_t timeout_ms)
{
    std::lock_guard<std::mutex> lock(g_deviceMutex);
    
    auto it = g_interfaceMap.find(handle);
    if (it == g_interfaceMap.end()) {
        firebolt_error_t error = {-1, ""};
        strncpy(error.message, "Invalid handle", sizeof(error.message) - 1);
        callback(result_storage, &error, user_data);
        return;
    }
    
    auto* interface = static_cast<firebolt::core::device::Device*>(it->second);
    
    // MANUAL REVIEW: Async operation handling
    // Call the C++ async method and attach callback
    // The operation needs to be properly awaited and the result converted
    (void)timeout_ms;  // Suppress unused warning
    firebolt_error_t error = {0, ""};
    strncpy(error.message, "Not implemented - async operation", sizeof(error.message) - 1);
    error.code = -2;
    
    callback(result_storage, &error, user_data);
}



// Event: firebolt_device_on_hdr_changed
firebolt_subscription_handle_t firebolt_device_on_hdr_changed(
    firebolt_device_handle_t handle,
    firebolt_device_hdr_capabilities_t* event_storage,
    firebolt_event_callback_t callback,
    void* user_data)
{
    std::lock_guard<std::mutex> lock(g_deviceMutex);
    
    auto it = g_interfaceMap.find(handle);
    if (it == g_interfaceMap.end()) {
        return nullptr;
    }
    
    auto* interface = static_cast<firebolt::core::device::Device*>(it->second);
    
    // MANUAL REVIEW: Event subscription implementation
    // Call C++ Subscribe with lambda wrapper
    // interface->firebolt_device_on_hdr_changed([callback, user_data, event_storage](const auto& result, bool cancelled) {
    //     // Convert result to C struct and invoke callback
    // });
    (void)event_storage;  // Suppress unused warning
    (void)callback;  // Suppress unused warning
    (void)user_data;  // Suppress unused warning
    (void)interface;  // Suppress unused warning
    return nullptr;  // TODO: Return FireboltSubscription* as handle
}



// Event: firebolt_device_on_dolby_atmos_experience_available_changed
firebolt_subscription_handle_t firebolt_device_on_dolby_atmos_experience_available_changed(
    firebolt_device_handle_t handle,
    bool* event_storage,
    firebolt_event_callback_t callback,
    void* user_data)
{
    std::lock_guard<std::mutex> lock(g_deviceMutex);
    
    auto it = g_interfaceMap.find(handle);
    if (it == g_interfaceMap.end()) {
        return nullptr;
    }
    
    auto* interface = static_cast<firebolt::core::device::Device*>(it->second);
    
    // MANUAL REVIEW: Event subscription implementation
    // Call C++ Subscribe with lambda wrapper
    // interface->firebolt_device_on_dolby_atmos_experience_available_changed([callback, user_data, event_storage](const auto& result, bool cancelled) {
    //     // Convert result to C struct and invoke callback
    // });
    (void)event_storage;  // Suppress unused warning
    (void)callback;  // Suppress unused warning
    (void)user_data;  // Suppress unused warning
    (void)interface;  // Suppress unused warning
    return nullptr;  // TODO: Return FireboltSubscription* as handle
}


} // extern "C"