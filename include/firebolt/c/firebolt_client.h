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

#ifndef FIREBOLT_C_CLIENT_H
#define FIREBOLT_C_CLIENT_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Type Definitions
// ============================================================================

typedef void* firebolt_client_handle_t;
typedef void* firebolt_operation_handle_t;
typedef void* firebolt_subscription_handle_t;
typedef void* firebolt_text_transport_handle_t;

// Callback types
typedef void (*firebolt_operation_callback_t)(uint64_t result_handle, void* user_data);
typedef void (*firebolt_event_callback_t)(uint64_t event_handle, bool cancelled, void* user_data);

// ============================================================================
// Client Lifecycle
// ============================================================================

/**
 * Creates a Firebolt client instance
 * @param transport_handle Handle to the text transport
 * @return Client handle, or NULL on failure
 */
firebolt_client_handle_t firebolt_client_create(firebolt_text_transport_handle_t transport_handle);

/**
 * Destroys a Firebolt client instance
 * @param handle Client handle
 */
void firebolt_client_destroy(firebolt_client_handle_t handle);

/**
 * Shuts down the client and waits for in-flight operations
 * @param handle Client handle
 */
void firebolt_client_shutdown(firebolt_client_handle_t handle);

// ============================================================================
// Request/Response
// ============================================================================

/**
 * Sends a JSON-RPC request
 * @param handle Client handle
 * @param method JSON-RPC method name
 * @param params_json Request parameters as JSON string
 * @return Operation handle
 */
firebolt_operation_handle_t firebolt_client_send(
    firebolt_client_handle_t handle,
    const char* method,
    const char* params_json);

/**
 * Gets the result of an operation (blocking)
 * @param handle Operation handle
 * @param timeout_ms Timeout in milliseconds
 * @return Result handle (uint64_t), or 0 on timeout/error
 */
uint64_t firebolt_operation_get(firebolt_operation_handle_t handle, uint32_t timeout_ms);

/**
 * Registers a callback for async completion
 * @param handle Operation handle
 * @param callback Callback function
 * @param user_data User data passed to callback
 */
void firebolt_operation_then(
    firebolt_operation_handle_t handle,
    firebolt_operation_callback_t callback,
    void* user_data);

/**
 * Cancels an operation
 * @param handle Operation handle
 * @return true if cancelled, false otherwise
 */
bool firebolt_operation_cancel(firebolt_operation_handle_t handle);

/**
 * Destroys an operation handle
 * @param handle Operation handle
 */
void firebolt_operation_destroy(firebolt_operation_handle_t handle);

// ============================================================================
// Event Subscription
// ============================================================================

/**
 * Subscribes to an event
 * @param handle Client handle
 * @param event Event name
 * @param callback Callback function
 * @param user_data User data passed to callback
 * @return Subscription handle
 */
firebolt_subscription_handle_t firebolt_client_subscribe(
    firebolt_client_handle_t handle,
    const char* event,
    firebolt_event_callback_t callback,
    void* user_data);

/**
 * Unsubscribes from an event
 * @param handle Subscription handle
 */
void firebolt_subscription_unsubscribe(firebolt_subscription_handle_t handle);

/**
 * Destroys a subscription handle
 * @param handle Subscription handle
 */
void firebolt_subscription_destroy(firebolt_subscription_handle_t handle);

// ============================================================================
// Interface Access
// ============================================================================

/**
 * Gets an interface by name
 * @param handle Client handle
 * @param interface_name Interface name (e.g., "Accessibility", "Device")
 * @return Interface handle (uint64_t), or 0 if not found
 */
uint64_t firebolt_client_get_interface(
    firebolt_client_handle_t handle,
    const char* interface_name);

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_CLIENT_H
