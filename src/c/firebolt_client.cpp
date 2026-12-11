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
#include "firebolt/c/firebolt_transport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/IFireboltTextTransport.h"
#include "firebolt/common/FireboltOperation.h"
#include "firebolt/common/FireboltSubscription.h"
#include <unordered_map>
#include <memory>
#include <mutex>

// Forward declaration of accessor from firebolt_transport.cpp
namespace firebolt {
namespace c {
namespace internal {
    firebolt::IFireboltTextTransport* get_text_transport(firebolt_text_transport_handle_t handle);
}
}
}

// Global handle maps (accessible from other C API files)
static std::unordered_map<firebolt_client_handle_t, firebolt::core::FireboltClient*> g_clientMap;
static std::mutex g_handleMutex;
static uint64_t g_nextHandle = 1;

namespace {
    // Operation handle management
    struct OperationWrapper {
        std::unique_ptr<firebolt::common::FireboltOperation<uint64_t>> operation;
        std::string result_json;
    };
    static std::unordered_map<firebolt_operation_handle_t, OperationWrapper*> g_operationMap;
    
    // Subscription handle management
    struct SubscriptionWrapper {
        std::unique_ptr<firebolt::common::FireboltSubscription> subscription;
        firebolt_event_callback_t callback;
        void* user_data;
    };
    static std::unordered_map<firebolt_subscription_handle_t, SubscriptionWrapper*> g_subscriptionMap;
}

// Accessor functions for handle maps (used by interface wrappers)
namespace firebolt {
namespace c {
namespace internal {
    firebolt::core::FireboltClient* get_client(firebolt_client_handle_t handle) {
        std::lock_guard<std::mutex> lock(g_handleMutex);
        auto it = g_clientMap.find(handle);
        return it != g_clientMap.end() ? it->second : nullptr;
    }
}
}
}

// ============================================================================
// Client Lifecycle
// ============================================================================

extern "C" {

firebolt_client_handle_t firebolt_client_create(firebolt_text_transport_handle_t transport_handle) {
    std::lock_guard<std::mutex> lock(g_handleMutex);
    
    // Get transport from shared map
    auto* transport = firebolt::c::internal::get_text_transport(transport_handle);
    if (!transport) {
        return nullptr;
    }
    
    // Create shared_ptr from raw pointer (no-op deleter since transport is managed separately)
    auto shared_transport = std::shared_ptr<firebolt::IFireboltTextTransport>(transport, [](firebolt::IFireboltTextTransport*){});
    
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
    
    std::lock_guard<std::mutex> lock(g_handleMutex);
    
    auto it = g_clientMap.find(handle);
    if (it == g_clientMap.end()) {
        return nullptr;
    }
    
    auto* client = it->second;
    firebolt::common::FireboltObject params;
    if (params_json) {
        params.fromString(params_json);
    }
    
    // Create operation wrapper
    auto op = std::make_unique<firebolt::common::FireboltOperation<uint64_t>>(
        client->Send<uint64_t>(method, params)
    );
    
    auto* wrapper = new OperationWrapper();
    wrapper->operation = std::move(op);
    
    firebolt_operation_handle_t op_handle = reinterpret_cast<firebolt_operation_handle_t>(g_nextHandle++);
    g_operationMap[op_handle] = wrapper;
    
    return op_handle;
}

uint64_t firebolt_operation_get(firebolt_operation_handle_t handle, uint32_t timeout_ms) {
    std::lock_guard<std::mutex> lock(g_handleMutex);
    
    auto it = g_operationMap.find(handle);
    if (it == g_operationMap.end()) {
        return 0;
    }
    
    auto* wrapper = it->second;
    auto result = wrapper->operation->Get(std::chrono::milliseconds(timeout_ms));
    
    if (result.IsSuccess()) {
        // Result is uint64_t (primitive), not an object
        wrapper->result_json = std::to_string(result.Value());
        return g_nextHandle++;  // Return a result handle
    }
    
    return 0;  // Error or timeout
}

void firebolt_operation_then(
    firebolt_operation_handle_t handle,
    firebolt_operation_callback_t callback,
    void* user_data) {
    // Async callback pattern not implemented in pilot - use blocking get
}

bool firebolt_operation_cancel(firebolt_operation_handle_t handle) {
    std::lock_guard<std::mutex> lock(g_handleMutex);
    
    auto it = g_operationMap.find(handle);
    if (it == g_operationMap.end()) {
        return false;
    }
    
    // FireboltOperation doesn't have a cancel method in current implementation
    return false;
}

void firebolt_operation_destroy(firebolt_operation_handle_t handle) {
    std::lock_guard<std::mutex> lock(g_handleMutex);
    
    auto it = g_operationMap.find(handle);
    if (it != g_operationMap.end()) {
        delete it->second;
        g_operationMap.erase(it);
    }
}

// ============================================================================
// Event Subscription
// ============================================================================

firebolt_subscription_handle_t firebolt_client_subscribe(
    firebolt_client_handle_t handle,
    const char* event,
    firebolt_event_callback_t callback,
    void* user_data) {
    
    std::lock_guard<std::mutex> lock(g_handleMutex);
    
    auto it = g_clientMap.find(handle);
    if (it == g_clientMap.end()) {
        return nullptr;
    }
    
    auto* client = it->second;
    
    // Create a lambda that will call the C callback
    // For the pilot, we'll store the callback and invoke it when events are delivered
    auto* wrapper = new SubscriptionWrapper();
    wrapper->callback = callback;
    wrapper->user_data = user_data;
    
    // Note: Full event subscription implementation requires:
    // 1. Type-erased callback storage
    // 2. Event delivery bridging from C++ to C
    // 3. Proper lifetime management
    // For pilot, we create a placeholder subscription
    wrapper->subscription = nullptr;
    
    firebolt_subscription_handle_t sub_handle = reinterpret_cast<firebolt_subscription_handle_t>(g_nextHandle++);
    g_subscriptionMap[sub_handle] = wrapper;
    
    return sub_handle;
}

void firebolt_subscription_unsubscribe(firebolt_subscription_handle_t handle) {
    std::lock_guard<std::mutex> lock(g_handleMutex);
    
    auto it = g_subscriptionMap.find(handle);
    if (it != g_subscriptionMap.end()) {
        auto* wrapper = it->second;
        if (wrapper->subscription) {
            // Unsubscribe logic would go here
        }
        // Keep the wrapper in map for destroy to clean up
    }
}

void firebolt_subscription_destroy(firebolt_subscription_handle_t handle) {
    std::lock_guard<std::mutex> lock(g_handleMutex);
    
    auto it = g_subscriptionMap.find(handle);
    if (it != g_subscriptionMap.end()) {
        delete it->second;
        g_subscriptionMap.erase(it);
    }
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
