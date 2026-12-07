---
title: "Firebolt Native C++ Client"
description: "C++ client library for Firebolt 9 API"
---

# Firebolt Native C++ Client

The Firebolt Native C++ client provides type-safe access to Firebolt 9 APIs for native applications.

## CMake Setup

Build the Firebolt Native client library first, then integrate it into your project:

```cmake
# Build Firebolt Native (from the firebolt-native directory)
cmake -S /path/to/firebolt-native -B build-firebolt-native
cmake --build build-firebolt-native

# In your project's CMakeLists.txt
# Add the Firebolt Native source directory
add_subdirectory(/path/to/firebolt-native build-firebolt-native)

# Link against the client libraries
target_link_libraries(your_target PRIVATE
    firebolt-core-client
    firebolt-common
    firebolt-websocket-transport  # or your chosen transport
)

# Add include directories
target_include_directories(your_target PRIVATE
    /path/to/firebolt-native/include
    /path/to/firebolt-native/transports/websocket/include
)
```

Alternatively, you can use the pre-built libraries:

```cmake
# Add include directories
target_include_directories(your_target PRIVATE
    /path/to/firebolt-native/include
    /path/to/firebolt-native/transports/websocket/include
)

# Link against pre-built libraries
target_link_libraries(your_target PRIVATE
    /path/to/firebolt-native/build/src/common/libfirebolt-common
    /path/to/firebolt-native/build/src/core/client/libfirebolt-core-client
    /path/to/firebolt-native/build/transports/websocket/libfirebolt-websocket-transport
)
```

## Header Locations

- **Core APIs**: `include/firebolt/core/`
- **Extension APIs**: `include/firebolt/extension/`
- **Common utilities**: `include/firebolt/common/`
- **Transports**: `transports/*/include/firebolt/transport/`

## Initialize Transport

Choose a transport implementation based on your needs:

### Example Transport (for testing)

```cpp
#include "firebolt/transport/ExampleTransport.h"

auto transport = std::make_shared<firebolt::transport::ExampleTransport>();
```

### WebSocket Transport

```cpp
#include "firebolt/transport/WebSocketTransport.h"

auto transport = std::make_shared<firebolt::transport::WebSocketTransport>();
```

### Secure Transport (Eyil)

```cpp
#include "firebolt/transport/SecureTransport.h"

auto transport = std::make_shared<firebolt::transport::SecureTransport>(
    /* Eyil configuration */
);
```

## Initialize Client

```cpp
#include "firebolt/core/FireboltClient.h"

using namespace firebolt::core;

// Initialize client with transport
FireboltClient client(transport);
```

## Get Module Interface

Once you have a client instance, get the interface for the module you want to use:

```cpp
#include "firebolt/core/Device.h"
#include "firebolt/core/Metrics.h"
#include "firebolt/extension/NRDP/nrdp.h"

using namespace firebolt::core::device;
using namespace firebolt::core::metrics;
using namespace firebolt::extension::nrdp;

// Get interfaces
auto& device = DeviceInterface(client);
auto& metrics = MetricsInterface(client);
auto& nrdp = NRDPInterface(client);
```

## API Usage Patterns

### Method Calls

**Async:**
```cpp
device.Uid().Then([](const firebolt::common::FireboltResult<std::string>& result) {
    if (result.IsSuccess()) {
        std::string uid = result.Value();
        // Use uid
    }
});
```

**Sync:**
```cpp
auto result = device.Uid().Get(std::chrono::milliseconds(5000));
if (result.IsSuccess()) {
    std::string uid = result.Value();
    // Use uid
}
```

### Event Subscriptions

```cpp
auto subscription = device.OnNameChanged([](const std::string& name, bool cancelled) {
    if (!cancelled) {
        // Handle name change
    }
});

// Subscription auto-unsubscribes when destroyed
```

## Modules

- [Core APIs](./api-docs/api/core/) - Device, display, metrics, and more
- [Extension APIs](./api-docs/api/extension/nrdp/) - NRDP extension
- [Extension APIs](./api-docs/api/extension/larboard/) - Larboard extension
