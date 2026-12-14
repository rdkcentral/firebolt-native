# Firebolt C API

ABI-stable C API for the Firebolt SDK. This API provides C-style functions, opaque handles, and C structs for model data, enabling binary compatibility across library updates and supporting custom extension plugins.

## Overview

The C API is designed to be ABI-stable across different compilers and library versions. It uses:
- **Opaque handles** (uint64_t) at the API boundary for maximum ABI stability
- **C structs** with fixed layout for ergonomic field access
- **Standard C naming conventions** (lowercase with underscores)

## Quick Start

```c
#include <firebolt/c/firebolt_client.h>
#include <firebolt/c/firebolt_transport.h>
#include <firebolt/c/firebolt_accessibility.h>
#include <stdio.h>

int main() {
    // Create transport
    firebolt_text_transport_handle_t transport = firebolt_text_transport_create();
    
    // Create client
    firebolt_client_handle_t client = firebolt_client_create(transport);
    
    // Create accessibility interface
    firebolt_accessibility_handle_t accessibility = firebolt_accessibility_create(client);
    
    // Get audio description (simple boolean)
    bool audio_desc = firebolt_accessibility_get_audio_description(accessibility);
    printf("Audio Description: %s\n", audio_desc ? "enabled" : "disabled");
    
    // Get voice guidance settings (C struct for simple models)
    firebolt_accessibility_voice_guidance_settings_t voice_settings;
    // TODO: Add get_all method for bulk access
    
    // Get closed captions settings (opaque handle for complex models)
    uint64_t cc_settings = firebolt_accessibility_get_closed_captions_settings(accessibility);
    
    // Cleanup
    firebolt_accessibility_destroy(accessibility);
    firebolt_client_destroy(client);
    firebolt_text_transport_destroy(transport);
    
    return 0;
}
```

## Naming Conventions

The C API follows POSIX/Unix naming conventions:

- **Functions**: `firebolt_<module>_<action>` (e.g., `firebolt_client_create`, `firebolt_accessibility_get_audio_description`)
- **Typedefs**: `firebolt_<name>_t` (e.g., `firebolt_client_handle_t`, `firebolt_accessibility_voice_guidance_settings_t`)
- **Parameters**: `user_data` (not `userData`)

## Handle Lifecycle

All handles must be explicitly destroyed:

```c
// Create
firebolt_client_handle_t client = firebolt_client_create(transport);

// Use
// ...

// Destroy
firebolt_client_destroy(client);
```

## Model Data

Model data is accessed through C structs for simple models and opaque handles for complex models:

```c
// Simple model with only primitive fields - C struct
firebolt_accessibility_voice_guidance_settings_t voice_settings;
// Access fields directly
voice_settings.enabled = true;
voice_settings.rate = 1.5;

// Complex model with arrays/nested objects - opaque handle
uint64_t cc_settings = firebolt_accessibility_get_closed_captions_settings(accessibility);
// Use accessor functions
bool enabled = closed_captions_settings_get_enabled(cc_settings);
```

## Event Subscriptions

Event callbacks receive the event data and a `cancelled` parameter:

```c
void on_cc_settings_changed(uint64_t event_data, bool cancelled, void* user_data) {
    if (cancelled) {
        printf("Subscription cancelled\n");
        return;
    }
    // Handle event data (event_data is an opaque handle)
    bool enabled = closed_captions_settings_get_enabled(event_data);
}

firebolt_subscription_handle_t sub = firebolt_accessibility_on_closed_captions_settings_changed(
    accessibility,
    on_cc_settings_changed,
    NULL
);

// Later, unsubscribe
firebolt_subscription_unsubscribe(sub);
firebolt_subscription_destroy(sub);
```

## Sync Context Pattern

The C API is async by nature, but you can block on async callbacks using a `SyncContext` pattern:

```cpp
#include <condition_variable>
#include <mutex>

struct SyncContext {
    std::condition_variable cv;
    std::mutex mtx;
    bool done = false;
    T result;
    firebolt_error_t error = {0};
};

// Usage
SyncContext ctx;
firebolt_accessibility_get_audio_description(
    accessibility,
    &ctx.result,
    [](void* result_storage, const firebolt_error_t* error, void* user_data) {
        auto* ctx = (SyncContext*)user_data;
        std::lock_guard<std::mutex> lock(ctx->mtx);
        ctx->done = true;
        if (error) {
            ctx->error = *error;
        }
        ctx->cv.notify_one();
    },
    &ctx,
    5000
);

std::unique_lock<std::mutex> lock(ctx.mtx);
ctx.cv.wait_for(lock, std::chrono::milliseconds(5000), [&]{ return ctx.done; });
// Now ctx.result has your value
```

## user_data Usage Patterns

The `user_data` parameter is an opaque pointer that is passed unchanged from the calling function to the callback. Common usage patterns:

| Pattern | user_data value | Use case |
|---------|----------------|----------|
| Blocking wrapper | Pointer to `SyncContext` | Block on async callback completion |
| Request correlation | Pointer to request context struct | Correlate async response with request |
| Object context | `this` pointer | Access object state in callback |
| No context | `NULL` | Callback doesn't need context |

## Building

Link against `libfirebolt-c.so`, which depends on `libfirebolt-core-client.so`, `libfirebolt-common.so`, `libfirebolt-websocket-transport.so`, and `libfirebolt-secure-transport.so`.

Use Docker for building to avoid websocketpp compilation issues on Mac and protoc issues for secure transports:

```bash
# Build using Docker
docker-compose run --rm shell
cd /workspace/build
cmake .. -DBUILD_TESTING=ON
make
```

```cmake
target_link_libraries(your_app PRIVATE firebolt-c)
```

## Migration from C++ API

The C++ header-only API remains functional. The C API is recommended for:
- Binary distribution
- ABI stability across library updates
- Custom extension plugins
- Cross-language integration

To migrate from C++ to C API:
1. Replace C++ template calls with C function calls
2. Replace C++ model structs with C structs or opaque handles
3. Replace C++ callbacks with C function pointers
4. Add handle lifecycle management (create/destroy)
