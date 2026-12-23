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
# Add include directories
target_include_directories(your_target PRIVATE
    /path/to/firebolt-native/include
    /path/to/firebolt-native/transports/websocket/include
)

# Link against pre-built libraries
target_link_libraries(your_target PRIVATE
    /path/to/firebolt-native/build/src/common/${CMAKE_SHARED_LIBRARY_PREFIX}firebolt-common${CMAKE_SHARED_LIBRARY_SUFFIX}
    /path/to/firebolt-native/build/src/core/${CMAKE_SHARED_LIBRARY_PREFIX}firebolt-core${CMAKE_SHARED_LIBRARY_SUFFIX}
    /path/to/firebolt-native/build/transports/websocket/${CMAKE_SHARED_LIBRARY_PREFIX}firebolt-core-transport${CMAKE_SHARED_LIBRARY_SUFFIX}
)
```

## Extension APIs Setup

Each extension module (NRDP, Larboard) builds as its own shared library,
`libfirebolt-<module>`, and is opt-in at configure time:

```bash
cmake -B build -DFIREBOLT_BUILD_NRDP=ON -DFIREBOLT_BUILD_LARBOARD=ON
```

Link against the per-module library/libraries you need:

```cmake
# In your project's CMakeLists.txt
target_link_libraries(your_target PRIVATE
    ...core libraries...
    /path/to/firebolt-native/build/src/extension/nrdp/${CMAKE_SHARED_LIBRARY_PREFIX}firebolt-nrdp${CMAKE_SHARED_LIBRARY_SUFFIX}
    /path/to/firebolt-native/build/src/extension/larboard/${CMAKE_SHARED_LIBRARY_PREFIX}firebolt-larboard${CMAKE_SHARED_LIBRARY_SUFFIX}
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

### Core APIs

Once you have a client instance, get the interface for the module you want to use:

```cpp
#include "firebolt/core/Device.h"
#include "firebolt/core/Metrics.h"

using namespace firebolt::core::device;
using namespace firebolt::core::metrics;

// Get interfaces
auto& device = GetDeviceHandle(client);
auto& metrics = GetMetricsHandle(client);
```

### Extension APIs

For extension modules, use the handle function pattern:

```cpp
#include "firebolt/extension/nrdp/NRDP.h"
#include "firebolt/extension/larboard/Larboard.h"

using namespace firebolt::extension::nrdp;
using namespace firebolt::extension::larboard;

// Get extension interfaces
auto& nrdp = GetNRDPHandle(client);
auto& larboard = GetLarboardHandle(client);
```

## API Usage Patterns

### Method Calls

**Async:**
```cpp
auto op = device.Uid();
op.Then([](const std::string& uid) {
    // Use uid
});
op.OnError([](const std::string& error) {
    // Handle error
});
```

**Sync:**
```cpp
auto uid = device.Uid().Get(std::chrono::milliseconds(5000));
// uid is std::string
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

- [Accessibility](api/accessibility) - Screen reader and accessibility features
- [Actions](api/actions) - Intent handling and action invocation
- [Advertising](api/advertising) - Advertising capabilities and controls
- [App Session](api/app-session) - Application lifecycle and session management
- [Audio](api/audio) - Audio playback and control
- [Audio Output](api/audio-output) - Audio output device management
- [Crypto](api/crypto) - Cryptographic operations via the secure gateway
- [Device](api/device) - Device information and capabilities
- [Discovery](api/discovery) - Device discovery and advertising
- [Display](api/display) - Display settings and capabilities
- [Lifecycle2](api/lifecycle2) - Application lifecycle events
- [Localization](api/localization) - Locale and language settings
- [Metrics](api/metrics) - Metrics and analytics
- [Network](api/network) - Network status and connectivity
- [Presentation](api/presentation) - Presentation management
- [Speech Synthesis](api/speech-synthesis) - Text-to-speech synthesis
- [Stats](api/stats) - Statistics and performance data
- [Text to Speech](api/text-to-speech) - Text-to-speech functionality
- [Video Output](api/video-output) - Video output device management
- [Window](api/window) - Window management
- [Larboard](api/larboard) - Larboard extension
- [NRDP](api/nrdp) - NRDP extension
