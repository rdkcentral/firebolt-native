# Proposal

## Why

The current header-only implementation pattern creates ABI stability risks. When interfaces change, all consumers must recompile. Versioned interfaces with separate implementations enable binary compatibility across interface versions, allowing consumers to link against older interface versions while newer versions can be introduced without breaking existing deployments.

## What Changes

- Move from header-only to header + separate .cpp implementation files
- Generate versioned interfaces (V1, V2, etc.) for each module
- Add builder pattern for interface version selection (e.g., `DeviceBuilder::CreateV1(client)`)
- Implement per-surface SO versioning (core, larboard, nrdp) with auto-increment on regeneration
- Move model serialization (write/read methods) from headers to .cpp files
- Generate versioned model types and enums when ABI-breaking changes occur
- Restructure build system with per-module CMake libraries
- Update header generator to process specs per-surface with versioning support

## Capabilities

### New Capabilities
- `versioned-interface-builder`: Builder pattern for creating versioned interface instances
- `surface-so-versioning`: Per-surface SO version management with auto-increment

### Modified Capabilities
- `spec-header-generator`: Update to support versioned interface generation, separate .cpp implementations, builder pattern, and per-surface invocation with SO version auto-increment

## Impact

- **Generator scripts**: `scripts/generate_headers.py` will be significantly modified to support versioning, .cpp generation, and per-surface processing
- **Spec format**: All module specs will require `baseline` field (default V1) and optional `version` tags on methods and types
- **Build structure**: New directory structure with `src/core/<module>/` and `src/extension/<module>/` each with CMakeLists.txt
- **Generated headers**: Headers will contain versioned interfaces (e.g., `IDeviceV1`, `IDeviceV2`) and builder classes instead of inline implementations
- **CMake targets**: New per-surface generation targets (`generate-core-headers`, `generate-larboard-headers`, etc.)
- **SO_VERSION files**: New `src/core/SO_VERSION`, `src/extension/larboard/SO_VERSION`, `src/extension/nrdp/SO_VERSION` files
- **Binary compatibility**: Consumers can link against specific interface versions without recompilation when only implementation changes
