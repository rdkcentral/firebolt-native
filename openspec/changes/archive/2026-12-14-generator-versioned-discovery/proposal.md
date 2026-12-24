# Proposal

## Why

The Discovery.watched action needs an `entityType` parameter to distinguish between linear channels and VOD programs. Adding this parameter requires ABI compatibility - existing clients must continue working without recompilation. Versioned interfaces (V1 baseline, V2 with entityType) enable this by preserving the original interface while adding the new parameter in a V2 interface.

## What Changes

- Add `entityType` enum parameter to Discovery.watched action (values: channel, program)
- Implement versioned interface support in the spec-header-generator, scoped to Discovery module only
- Generate `IDiscoveryV1` (baseline) and `IDiscoveryV2` (extends V1) interfaces
- Generate `WatchedParamsV1` and `WatchedParamsV2 : WatchedParamsV1` model types with C++ inheritance
- Generate `DiscoveryV1` and `DiscoveryV2 : DiscoveryV1` implementation classes
- Generate `GetDiscoveryV1Handle()` and `GetDiscoveryV2Handle()` functions
- Generate separate .cpp files: `src/core/DiscoveryV1.cpp` and `src/core/DiscoveryV2.cpp`
- Increment `src/core/SO_VERSION`

## Capabilities

### New Capabilities

None

### Modified Capabilities

- `api/core/discovery`: Add `entityType` parameter to watched action with version tagging
- `spec-header-generator`: Implement versioned interface generation (baseline parsing, version tag parsing, versioned model type inheritance, versioned interface/implementation generation), scoped to Discovery module only

## Impact

- **Generator**: `scripts/generate_headers.py` - add version parsing, versioned model type generation, versioned interface/implementation generation
- **Discovery spec**: Add EntityType enum, version tags on watched action and entityType param
- **Generated code**: Discovery.h, DiscoveryV1.cpp, DiscoveryV2.cpp with versioned interfaces
- **Build system**: SO_VERSION increment in src/core/SO_VERSION
- **ABI**: Existing clients using Discovery V1 continue to work; new clients can use Discovery V2 with entityType
