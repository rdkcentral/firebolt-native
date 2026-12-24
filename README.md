# Firebolt Native C++ Client Library

This repository contains the Firebolt C++ client library for multiple surfaces.

## Project Structure

```
firebolt-native/
├── CMakeLists.txt                          # Root CMake configuration
├── Dockerfile                              # Docker image for building both implementations
├── docker-compose.yml                      # Docker Compose configuration
├── docker-build.sh                         # Helper script for Docker builds
├── build-docker.sh                         # Script for building with eyil-secure-gateway
├── cmake/                                  # CMake modules
│   ├── CompilerFlags.cmake                # Common compiler flags
│   ├── FindProtobuf.cmake                  # Protobuf library (placeholder)
│   ├── FindGRPC.cmake                      # gRPC library (placeholder)
│   ├── FindZMQ.cmake                       # ZMQ library (placeholder)
│   ├── FindWebSocketPP.cmake               # WebSocket++ library finder
│   └── FindAsio.cmake                      # Asio library finder
│
├── include/                                # Public headers
│   └── firebolt/
│       ├── IFireboltTextTransport.h        # Text-based transport interface (WebSocket)
│       └── IFireboltBufferTransport.h      # Buffer-based transport interface (Protobuf/UDS)
│
├── src/
│   ├── common/                             # Shared utilities
│   │   ├── include/firebolt/common/
│   │   │   ├── Logging.h
│   │   │   └── Utils.h
│   │   └── src/
│   │       ├── Logging.cpp
│   │       └── Utils.cpp
│   │
│   ├── core/                               # Firebolt Core
│   │   ├── client/                         # CoreClient library
│   │   │   ├── include/firebolt/core/
│   │   │   │   └── CoreClient.h
│   │   │   └── src/
│   │   │       └── CoreClient.cpp
│   │   └── generated/                     # Auto-generated headers
│   │
│   ├── crypto/                             # Firebolt Crypto (requires eyil)
│   │   ├── client/                         # CryptoClient library
│   │   │   ├── include/firebolt/crypto/
│   │   │   │   └── CryptoClient.h
│   │   │   └── src/
│   │   │       └── CryptoClient.cpp
│   │   └── generated/                     # Auto-generated headers
│   │
│   └── media/                              # Firebolt Media (requires eyil)
│       ├── client/                         # MediaClient library
│       │   ├── include/firebolt/media/
│       │   │   └── MediaClient.h
│       │   └── src/
│       │       └── MediaClient.cpp
│       └── generated/                     # Auto-generated headers
│
├── transports/                             # Transport implementations
│   ├── example/                           # Example in-memory transport
│   │   ├── include/firebolt/transport/
│   │   │   └── ExampleTransport.h
│   │   └── src/
│   │       └── ExampleTransport.cpp
│   ├── secure/                            # Secure transport (requires eyil)
│   │   ├── include/firebolt/transport/
│   │   │   └── SecureTransport.h
│   │   └── src/
│   │       └── SecureTransport.cpp
│   └── websocket/                         # WebSocket transport
│       ├── include/firebolt/transport/
│       │   └── WebSocketTransport.h
│       ├── src/
│       │   └── WebSocketTransport.cpp
│       └── tests/
│           └── unit/
│               └── test_websocket_transport.cpp
│
└── tests/
    └── integration/                        # Integration tests (requires eyil)
        ├── test_unified_client.cpp
        └── test_websocket_lifecycle.cpp
```

## Build Instructions

### Quick Start (Recommended)

The easiest way to build and test the project is using Docker with the provided helper scripts:

```bash
# Build WebSocket transport implementation
./docker-build.sh build-ws

# Test WebSocket transport implementation
./docker-build.sh test-ws

# Build Eyil protocol implementation (requires eyil-secure-gateway)
./docker-build.sh build-eyil

# Test Eyil protocol implementation (requires build-eyil first)
./docker-build.sh test-eyil

# Open interactive shell in container
./docker-build.sh shell
```

### Local Build

**Prerequisites:**
- CMake 3.15 or higher
- C++17 compatible compiler
- Protobuf (found via `find_package(Protobuf REQUIRED)`). Tested with 7.36.2 from Homebrew. No minimum version is enforced yet.

**Building:**

```bash
# Configure the project
cmake -S . -B build

# Build the project
cmake --build build

# Clean build
cmake --build build --clean-first
```

**Building specific libraries:**

```bash
cmake --build build --target firebolt-core
```

`firebolt-common` is a static build-time archive folded into `libfirebolt-core`
(`--whole-archive`); it is not deployed or linked by consumers. Output
(`.dylib` on macOS, `.so` on Linux):

- `build/src/core/libfirebolt-core`

The client is distributed as compiled shared libraries, not headers. Each
surface builds its own versioned library — `libfirebolt-core.so.<N>` for the
core surface (currently `SO_VERSION` 5) and `libfirebolt-<module>.so.<N>` per
enabled extension module (NRDP, Larboard). Public headers under
`include/firebolt/` define the ABI surface; the Pimpl pattern keeps
implementation details out of them so library updates do not force consumer
recompilation. See [`LOCAL_ABI.md`](LOCAL_ABI.md) for the compatibility window
and `SO_VERSION` management process, and the "ABI and Versioning" section
below for caller rules.

**Out-of-tree build:**

```bash
# Build in a different directory
cmake -S /path/to/firebolt-native -B /tmp/firebolt-build
cmake --build /tmp/firebolt-build
```

### Docker Build

The Dockerfile supports building both the eyil protocol implementation and the websocket transport implementation.

#### Implementation Options

The project supports two transport implementations:

1. **WebSocket Transport** - Local implementation using WebSocket++ and Asio
   - Use for development and testing without external dependencies
   - No additional repositories required
   - Supports JSON-RPC over WebSocket

2. **Eyil Protocol** - Production implementation using eyil-secure-gateway
   - Use for production builds with the full protocol stack
   - Requires access to eyil-secure-gateway repository
   - Supports Protobuf over ZeroMQ

The build system automatically detects which dependencies are available and builds the appropriate components.

#### Building with Eyil Protocol

For local Linux builds that mirror the Yocto environment, use the provided Dockerfile and build script. This is a two-stage process:

1. Build and install eyil-secure-gateway (provides EyilProtocol and EyilClient)
2. Build firebolt-native (consumes the installed packages)

**Prerequisites:**
- Docker installed locally
- Access to eyil-secure-gateway repository

**Using helper script (recommended):**

```bash
./docker-build.sh build-eyil
```

**Manual build steps:**

```bash
# Build the Docker image
docker build -t firebolt-native-build .

# Run the two-stage build
# Set EYIL_GATEWAY_DIR to point to your eyil-secure-gateway checkout
docker run --rm \
    -v /path/to/eyil-secure-gateway:/workspace/eyil-secure-gateway \
    -v /path/to/firebolt-native:/workspace/firebolt-native \
    -v /path/to/firebolt-build:/workspace/build \
    -e EYIL_GATEWAY_DIR=/workspace/eyil-secure-gateway \
    firebolt-native-build \
    /workspace/firebolt-native/build-docker.sh
```

The build script:
1. Configures and builds eyil-secure-gateway with `-DCMAKE_INSTALL_PREFIX=/usr`
2. Installs eyil-secure-gateway to `/usr` in the container
3. Configures and builds firebolt-native (which finds EyilProtocol and EyilClient via `find_package`)

**Note:** The script requires sudo privileges during the eyil-secure-gateway installation step.

#### Building with WebSocket Transport

For building the websocket transport implementation (without eyil), use the Dockerfile directly:

**Using helper script (recommended):**

```bash
# Build
./docker-build.sh build-ws

# Run tests
./docker-build.sh test-ws
```

**Manual build steps:**

```bash
# Build the Docker image
docker build -t firebolt-native-ws .

# Build the project inside the container
docker run --rm \
    -v $(pwd):/workspace \
    firebolt-native-ws \
    bash -c "cd /workspace && mkdir build && cd build && cmake .. -DBUILD_TESTING=ON && make"

# Run the websocket transport tests
docker run --rm \
    -v $(pwd):/workspace \
    firebolt-native-ws \
    bash -c "cd /workspace/build && ./transports/websocket/test_websocket_transport"
```

**Dockerfile includes:**
- WebSocket++ 0.8.2 (header-only library)
- Asio 1.12.2 (standalone, header-only library)
- Protobuf 3.21.12 (for protobuf_generate_cpp support)
- Google Test (for testing)

The CMake build system conditionally builds the websocket transport if WebSocket++ and Asio are found.

#### Using Docker Compose

For more complex workflows, use docker-compose with profiles:

```bash
# Build websocket transport
docker-compose --profile websocket run websocket-build

# Test websocket transport
docker-compose --profile websocket run websocket-test

# Build eyil protocol
docker-compose --profile eyil run eyil-build

# Open interactive shell
docker-compose run shell
```

#### Available Helper Scripts

**docker-build.sh** - Main helper script for Docker builds:

```bash
./docker-build.sh build-ws     # Build websocket transport
./docker-build.sh test-ws      # Test websocket transport
./docker-build.sh build-eyil   # Build eyil protocol (requires eyil-secure-gateway)
./docker-build.sh test-eyil    # Test eyil protocol (requires build-eyil first)
./docker-build.sh shell        # Open interactive shell
./docker-build.sh help         # Show help message
```

### Running Tests

Tests use GoogleTest. If it is not installed, CMake skips them with a "GTest not found" message
and ctest reports no tests. On macOS, install it with `brew install googletest`.

#### Running Tests with Docker

The easiest way to run tests is using the helper scripts:

```bash
# Test WebSocket transport
./docker-build.sh test-ws
```

For eyil protocol tests, use the helper script:

```bash
# Build with eyil
./docker-build.sh build-eyil

# Run tests with eyil
./docker-build.sh test-eyil
```

Or manually run ctest in the container:

```bash
docker run --rm \
    -v $(pwd):/workspace/firebolt-native \
    -v "$(pwd)/build-eyil":/workspace/build \
    firebolt-native-eyil \
    bash -c "cd /workspace/build/firebolt-native && LD_LIBRARY_PATH=/workspace/build/eyil-gateway ctest --output-on-failure"
```

#### Running Tests Locally

Run the tests with the helper script, which configures, builds, and runs ctest:

```bash
scripts/run-tests.sh                        # all tests
scripts/run-tests.sh unit                   # unit tests only
scripts/run-tests.sh integration            # integration tests only
scripts/run-tests.sh all out-dir            # use another build directory (default: build)
```

The second argument is the build directory, relative to the repository root, and works with every suite.
The script stops at the first failed build step and exits non-zero if any test fails.

| Suite       | Tests (requires eyil)                     | Tests (websocket)          |
|-------------|--------------------------------------------|----------------------------|
| unit        | `test_unified_client`                     | `test_websocket_transport` |
| integration | `test_unified_client`                    | -                          |

To run ctest directly, build first and then run it against the build directory:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

**Note:** Integration tests require eyil-secure-gateway to be built and installed. WebSocket transport tests can run without eyil dependencies.

## Transport Architecture

The library uses runtime dependency injection for transports with protocol-specific interfaces:

- **IFireboltTextTransport**: For text-based protocols (e.g., WebSocket with JSON-RPC)
- **IFireboltBufferTransport**: For buffer-based protocols (e.g., Protobuf over Unix Domain Socket)

Each surface client accepts the appropriate transport interface:

```cpp
// Core uses text transport (WebSocket)
#include "firebolt/IFireboltTextTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/transport/ExampleTransport.h"

auto transport = std::make_shared<firebolt::transport::ExampleTransport>();
firebolt::core::FireboltClient client(transport);

// Buffer transport (Protobuf envelopes over UDS) uses the same client
#include "firebolt/IFireboltBufferTransport.h"
#include "firebolt/core/FireboltClient.h"

std::shared_ptr<firebolt::IFireboltBufferTransport> bufferTransport = MakeBufferTransport();
firebolt::core::FireboltClient bufferClient(bufferTransport);
// The client wraps outgoing JSON-RPC in the RPC envelope and unwraps
// incoming envelopes, presenting the same Send/Subscribe interface
```

This enables:
- Testability with mock transports
- Partner extensibility with custom transports
- Flexible protocol selection at runtime
- Type-safe separation between text and binary protocols
- Identical response correlation, subscription ACK, and event routing on both transports

## Writing Application Code

Applications consume the SDK as compiled shared libraries — there is no
source-level `firebolt-common` to link. Link `libfirebolt-core` for the core
modules and `libfirebolt-<module>` for each extension you enable (e.g.
`libfirebolt-nrdp`, `libfirebolt-larboard`); the common operation/subscription
types ship inside `libfirebolt-core`.

### Client and module handles

Create one `FireboltClient` per transport, then obtain module interfaces via
their `Get<Module>Handle` factories. Handles are interface references owned by
the client — do not delete them and keep the client alive for the handle's
lifetime:

```cpp
#include "firebolt/IFireboltTextTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Audio.h"
#include "firebolt/transport/WebSocketTransport.h"

// WebSocketTransport reads the endpoint from the FIREBOLT_ENDPOINT
// environment variable. The client opens the transport lazily on the
// first Send/Subscribe.
auto transport = std::make_shared<firebolt::transport::WebSocketTransport>();
firebolt::core::FireboltClient client(transport);

firebolt::core::audio::IAudio& audio = firebolt::core::audio::GetAudioHandle(client);
```

### Requests: typed operations

Every request returns a typed operation object (`UInt64Operation`,
`BoolOperation`, `StringOperation`, module-specific result types, ...). Two
completion styles:

```cpp
// Synchronous: blocks up to timeout, throws OperationError on
// timeout, cancellation, JSON-RPC error, or malformed payload.
uint64_t volume = audio.GetVolume().Get(std::chrono::milliseconds(2000));

// Asynchronous: Then() fires only on a successfully deserialized result;
// OnError() fires on transport/JSON-RPC errors AND on local parse failures.
auto op = audio.GetVolume();
op.Then([](uint64_t v) { /* use v */ });
op.OnError([](const std::string& msg) { /* handle failure */ });
```

`Then` never runs when deserialization fails — the failure is routed to
`OnError` with a `"Malformed operation response: ..."` message. Register
`OnError` before the response arrives for the normal path; callbacks registered
after completion still observe a recorded local error.

### Subscriptions: typed event handles

`On<Change>` methods return typed subscription handles. Keep the handle alive
for as long as you want events; destroying or `Unsubscribe()`-ing it removes
the listener:

```cpp
auto sub = audio.OnVolumeChanged(
    [](uint64_t volume, bool cancelled) {
        if (!cancelled) { /* volume changed */ }
    });
// ... later:
sub.Unsubscribe();
```

The `cancelled` flag is set when the gateway reports the subscription was
cancelled (e.g. on disconnect). All `Then`/`OnError`/event callbacks run on an
internal dispatcher thread — never block in them, and do not call back into
the transport.

### Extension modules

Extensions use the identical pattern against the same `FireboltClient`:

```cpp
#include "firebolt/extension/nrdp/NRDP.h"

auto& nrdp = firebolt::extension::nrdp::GetNRDPHandle(client);
auto interfaces = nrdp.Interfaces();   // InterfacesOperation
interfaces.Then([](const std::vector<Interface>& list) { /* ... */ });
interfaces.OnError([](const std::string& msg) { /* ... */ });
```

Link only `libfirebolt-core` and the extension's own `libfirebolt-<module>` —
extensions resolve common types from core and must not link `firebolt-common`.

## ABI and Versioning

`FireboltClient` is the single client entry point for both transport kinds:
construct it with either a `std::shared_ptr<IFireboltTextTransport>` (WebSocket /
JSON-RPC) or a `std::shared_ptr<IFireboltBufferTransport>` (Protobuf envelopes
over UDS via eyil-secure-gateway). There is no separate secure client; the
buffer transport's envelopes are wrapped/unwrapped inside the client.

Adding the buffer-transport constructor changed the public interface, so
`src/core/SO_VERSION` was bumped (3 -> 4). Any change to published headers under
`include/firebolt/` is ABI-breaking and requires an SO_VERSION increment plus a
rebuild of dependents. Caller build rules (compiler family, standard library,
`_GLIBCXX_USE_CXX11_ABI`, RTTI, enum/packing flags) are recorded in
[`LOCAL_ABI.md`](LOCAL_ABI.md), which satisfies the `_meta/common` Project ABI
Policy File requirement.

## Adding a New Surface

To add a new surface:

1. Create the directory structure:
   ```
   src/<surface>/
   ├── client/
   │   ├── include/firebolt/<surface>/
   │   └── src/
   └── generated/
   ```

2. Add a CMakeLists.txt in `src/<surface>/`:
   ```cmake
   add_subdirectory(client)
   ```

3. Add a CMakeLists.txt in `src/<surface>/client/`:
   ```cmake
   add_library(firebolt-<surface>-client SHARED
       src/<Surface>Client.cpp
   )

   target_include_directories(firebolt-<surface>-client PUBLIC
       include
       ${CMAKE_SOURCE_DIR}/include
   )
   ```

4. Add the subdirectory to the root CMakeLists.txt:
   ```cmake
   add_subdirectory(src/<surface>)
   ```

5. Create the client header and implementation following the pattern of existing surfaces.

## Implementing a Custom Transport

To implement a custom transport, choose the appropriate interface based on your protocol:

### Text-Based Transport (WebSocket, JSON-RPC)

1. Create the directory structure:
   ```
   transports/<transport-name>/
   ├── include/firebolt/transport/
   └── src/
   ```

2. Add a CMakeLists.txt:
   ```cmake
   add_library(firebolt-<transport-name>-transport SHARED
       src/<TransportName>Transport.cpp
   )

   target_include_directories(firebolt-<transport-name>-transport PUBLIC
       include
       ${CMAKE_SOURCE_DIR}/include
   )
   ```

3. Inherit from `IFireboltTextTransport`:
   ```cpp
   #include "firebolt/IFireboltTextTransport.h"

   namespace firebolt {
   namespace transport {

   class CustomTextTransport : public IFireboltTextTransport {
   public:
       bool open() override;
       bool isConnected() override;
       void onConnectionStatusChanged(
           std::function<void(bool, const std::string&)> callback) override;
       bool send(const std::string& message) override;
       void onMessageReceived(
           std::function<void(const std::string&)> callback) override;
       void disconnect() override;
   };

   } // namespace transport
   } // namespace firebolt
   ```

### Buffer-Based Transport (Protobuf, UDS)

Follow the same structure but inherit from `IFireboltBufferTransport`:

```cpp
#include "firebolt/IFireboltBufferTransport.h"

namespace firebolt {
namespace transport {

class CustomBufferTransport : public IFireboltBufferTransport {
public:
    bool open() override;
    bool isConnected() override;
    void onConnectionStatusChanged(
        std::function<void(bool, const std::string&)> callback) override;
    bool send(const std::vector<uint8_t>& data) override;
    void onMessageReceived(
        std::function<void(const std::vector<uint8_t>&)> callback) override;
    void disconnect() override;
};

} // namespace transport
} // namespace firebolt
```

4. Implement the methods according to your protocol.

## License

All source files must include the Apache 2.0 license header at the top:

```cpp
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
```

## License Header Requirement

All new source files (.h and .cpp) must include the Apache 2.0 license header shown above. This ensures consistent licensing across the codebase and compliance with RDK Management's licensing requirements.

## Module Generation Workflow

Module artifacts are generated from the OpenSpec specs in
`openspec/specs/api/<surface>/<module>/` (`core` or `extension`) following
the `_meta/common` and `_meta/core` standards, which apply to both native
surfaces.

### Generating or Regenerating a Module

Use the `generate-module` skill (`.devin/skills/generate-module/SKILL.md`). It
covers the full workflow: read the spec frontmatter, apply `_meta/common` +
`_meta/core` rules and an exemplar module, emit header/cpp/unit-test artifacts,
then run the gates below before adopting the output.

### Verification Gates

Every generated or hand-edited module MUST pass:

```bash
# Spec coverage: every action/property/event/type in the spec frontmatter
# appears in the generated header and implementation
python3 scripts/verify_spec_coverage.py \
    --spec openspec/specs/api/<surface>/<module>/spec.md \
    --header <header-path> \
    --impl <impl-path>

# Build (Docker is the supported verification environment)
docker run --rm -v "$PWD":/workspace -w /workspace firebolt-native-build:latest \
    ninja -C build-docker firebolt-core
```

For `core` modules `<header-path>`/`<impl-path>` are
`include/firebolt/core/<Module>.h` / `src/core/<Module>.cpp`; for
`extension` modules they are
`include/firebolt/extension/<module>/<Module>.h` /
`src/extension/<module>/<Module>.cpp`.

### Extension Libraries

Each extension module (NRDP, Larboard) builds as its own shared library,
`libfirebolt-<module>`, consuming the unified `FireboltClient`. They are
opt-in via per-module CMake options (both default OFF):

```bash
cmake -B build -DFIREBOLT_BUILD_NRDP=ON -DFIREBOLT_BUILD_LARBOARD=ON
```

Public headers install via `-DFIREBOLT_INSTALL_NRDP=ON` /
`-DFIREBOLT_INSTALL_LARBOARD=ON`; the shared library installs automatically
when its module is built. Extension artifacts are generated with the same
`generate-module` skill and verification gates as core modules.

### Spec Sync Workflow

API specs are copied from firebolt-js-client to the local `openspec/specs/api/core/` directory. To update specs when firebolt-js-client changes:

1. Copy updated specs from firebolt-js-client:
   ```bash
   cp /path/to/firebolt-js-client/openspec/specs/api/<module>/spec.md \
      openspec/specs/api/core/<module>/spec.md
   ```

2. Regenerate the module artifacts with the `generate-module` skill and re-run
   the verification gates above.

3. Review and commit the updated generated files

### Security

Dependencies are pinned in `scripts/requirements.txt` to ensure reproducible builds. Always run vulnerability scanning before using the generator:

```bash
pip-audit -r scripts/requirements.txt
```

If vulnerabilities are found, update the pinned versions in requirements.txt and reinstall dependencies.

## API Documentation

The project includes auto-generated API documentation built from OpenSpec specifications using VitePress.

### Building Documentation Locally

**Prerequisites:**
- Node.js 20 or higher
- npm

**Setup:**
```bash
# Install dependencies
npm install
```

**Build and view documentation:**
```bash
# Convert specs to markdown and start dev server
npm run docs:dev

# Or just convert specs without starting dev server
npm run docs:convert

# Build for production
npm run docs:build
```

The documentation will be available at http://localhost:5173/

### Documentation Structure

The documentation is organized as:
- **Landing page** - CMake setup, transport initialization, and client instantiation
- **Core APIs** - Device, Display, Metrics, Network, and more
- **Extension APIs** - NRDP, Larboard, and custom extensions
- **Secure APIs** - Crypto client (`firebolt::crypto`, see [api/crypto](docs/api/crypto.md) and `openspec/specs/api/crypto/spec.md`)

### Auto-Generation

Documentation is automatically generated from OpenSpec YAML specifications in `openspec/specs/api/`:

```bash
# Regenerate documentation from specs
npm run docs:convert
```

The conversion script:
- Filters for native-only and both-platform APIs
- Generates C++ code examples with async (`.Then()`) and sync (`.Get(timeout)`) patterns
- Includes setup sections with header includes and interface instantiation
- Normalizes all module versions to 9.0

### GitHub Pages Deployment

Documentation is automatically deployed to GitHub Pages via GitHub Actions when pushing to the `develop` branch. The deployment URL is:

```
https://rdkcentral.github.io/firebolt-native/api-docs/
```

## Crypto Implementation Standards

Crypto client code (`src/crypto/`) must follow the implementation standards
defined in the OpenSpec meta-spec at
[`openspec/specs/_meta/crypto/`](openspec/specs/_meta/crypto/README.md).

These standards cover ABI compatibility (Pimpl), versioned namespaces and
interface inheritance, the async operation pattern, shared buffer management,
error handling, protobuf adaptation, and header organization. They are
normative — every crypto implementation must satisfy them.

**When implementing crypto features:**

1. Read `openspec/specs/_meta/crypto/spec.md` for the requirements.
2. Use the reference docs (`patterns.md`, `operations.md`,
   `shared-buffer.md`, `versioning.md`, `errors.md`) for code examples.
3. Before submitting, walk `CHECKLIST.md` — it maps to every requirement.

The API surface itself (method names, parameters, types) is specified
separately and is not covered by this meta-spec.

