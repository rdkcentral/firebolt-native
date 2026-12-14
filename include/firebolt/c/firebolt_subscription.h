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

#ifndef FIREBOLT_C_SUBSCRIPTION_H
#define FIREBOLT_C_SUBSCRIPTION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ============================================================================
// Subscription Handle
// ============================================================================

// Opaque handle for event subscriptions
// Returned by interface event subscription methods (e.g., firebolt_accessibility_on_audio_description_changed)
// Must be destroyed with firebolt_subscription_destroy() after use
typedef void* firebolt_subscription_handle_t;

// ============================================================================
// Subscription Lifecycle
// ============================================================================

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

#ifdef __cplusplus
}
#endif

#endif // FIREBOLT_C_SUBSCRIPTION_H
