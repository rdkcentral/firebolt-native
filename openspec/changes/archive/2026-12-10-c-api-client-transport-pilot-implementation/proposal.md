# Proposal

## Why

The existing C API headers are generated but the C wrapper implementations are placeholder skeletons with TODO comments. Before deciding on code generation for all 20+ interfaces, we need to implement actual C wrappers that bridge to the existing C++ FireboltClient and transport implementations to validate the patterns and identify common abstractions.

## What Changes

- Implement `firebolt_client.cpp/h` - C wrapper that bridges to C++ FireboltClient for lifecycle, send (blocking get), subscribe, and unsubscribe operations
- Implement `firebolt_transport.cpp/h` - C wrapper that bridges to C++ WebSocketTransport (text) and SecureTransport (buffer) for connection management
- Implement `firebolt_advertising.cpp/h` - pilot interface implementation for advertisingId method (structured response with enums)
- Implement `firebolt_discovery.cpp/h` - pilot interface implementation for watched method (complex request params with required/optional fields)
- Implement `firebolt_accessibility.cpp/h` - pilot interface implementation for properties and events with structured payloads and arrays
- Add C tests for the pilot implementations to verify functionality
- Enhance mock server control socket to support request-response handling for integration testing
- Add error handling support to C API with optional error parameter pattern
- **Manual implementation approach**: The header generator (`generate_c_headers.py`) is useful for initial scaffolding but should not be used after manual implementations are in place, as it doesn't account for async/sync patterns in the C++ API and would overwrite manual work
- Document the patterns and learnings to inform future code generation decision

**No breaking changes**: Existing C++ API remains functional.

## Capabilities

### New Capabilities

- `c-api-implementation`: ABI-stable C API implementation that provides C-style wrappers over existing C++ FireboltClient and transport implementations, enabling binary compatibility across library updates.

### Modified Capabilities

None. This is an implementation of the C API that was previously designed but not implemented. No existing spec-level behavior changes.

## Impact

- **New implementation files**: `src/c/firebolt_client.cpp`, `src/c/firebolt_transport.cpp`, `src/c/firebolt_advertising.cpp`, `src/c/firebolt_discovery.cpp`, `src/c/firebolt_accessibility.cpp`
- **Updated C headers**: The C headers were regenerated with error handling support; manual implementations were restored after regeneration
- **Header generator consideration**: The `generate_c_headers.py` script is useful for initial scaffolding but should not be used after manual implementations are in place. It doesn't account for async/sync patterns in the C++ API (e.g., methods return `FireboltOperation<T>` not immediate results) and would overwrite manual work. Future code generation should either be smart enough to preserve manual edits or be used only for new interfaces, not regenerating existing ones.
- **New test files**: `tests/c/test_client.cpp`, `tests/c/test_transport.cpp`, `tests/c/test_advertising.cpp`, `tests/c/test_discovery.cpp`, `tests/c/test_accessibility.cpp`
- **Build system**: Update `src/c/CMakeLists.txt` to compile new implementations
- **Existing code**: C++ FireboltClient, WebSocketTransport, SecureTransport, and generated interfaces are reused without modification
- **Dependencies**: libfirebolt-c.so depends on libfirebolt-core-client.so, libfirebolt-common.so, libwebsocketpp, libasio
- **Build environment**: Use Docker for building and testing to avoid websocketpp compilation issues on Mac and potential protoc issues for secure transports
- **Mock server**: Enhance mock WebSocket server control socket to support request-response handling for integration testing
