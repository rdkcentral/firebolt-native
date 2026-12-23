# Proposal

## Why

The current header-only implementation exposes private members and template implementations in public headers, making binary compatibility impossible. As we prepare to distribute the Firebolt SDK as shared libraries to partners, we need ABI stability to allow library updates without forcing consumer recompilation. Without Pimpl, any change to private members, templates, or dependencies breaks binary compatibility.

## What Changes

- **BREAKING**: Apply Pimpl (Pointer to Implementation) pattern to all public classes in libfirebolt-core
- **BREAKING**: Replace template-based `Send<T>` with custom operation types (BoolOperation, StringOperation, AdvertisingIdOperation, etc.)
- **BREAKING**: Replace template-based `Subscribe<T>` with non-templated Subscribe with typed callbacks
- **BREAKING**: Remove FireboltModel<T> CRTP entirely — no templates at library boundary
- **BREAKING**: Move all implementation details from headers to .cpp files
- **BREAKING**: Generated models (LifecycleState, DeviceInfo, etc.) use Pimpl with typed accessor methods instead of CRTP
- Create common operation types in libfirebolt-common (BoolOperation, StringOperation, IntOperation, DoubleOperation, UInt64Operation)
- Create custom operation types in module headers (AdvertisingIdOperation in Advertising.h, HdrCapabilitiesOperation in Device.h)
- All operation types follow Pimpl pattern with implementation in .cpp files
- Move generated interface implementations from inline headers to compiled .cpp files
- Make FireboltObject internal to library (not in public headers)
- Apply Pimpl to all module classes (Discovery, Device, Lifecycle, etc.)
- Update code generators to produce Pimpl models with typed accessors, custom operation classes, and separate implementation files — **superseded**: moved to `meta-specs` + `unified-client-llm-generation` changes (meta-spec-driven generation replaces Python template updates)
- Generated interface headers (Lifecycle.h, Discovery.h) use custom operation types for typed API

## Capabilities

### New Capabilities

- `binary-compatibility`: Defines the ABI stability requirements and Pimpl pattern for all Firebolt client libraries

### Modified Capabilities

- `api-header-client`: Changes the API from template-based Send<T>/Subscribe<T> to custom operation types and typed callbacks, and moves from header-only to compiled library distribution

## Impact

- All public headers for libfirebolt-core will change to expose only opaque pointers to implementation
- FireboltModel<T> and FireboltObject will be removed from public API
- Generated models will use Pimpl with typed accessor methods (e.g., state.getState())
- Custom operation types provide type-safe sync and async APIs without templates
- Common operations (bool, string, int, etc.) reused across modules via libfirebolt-common
- Custom operations (module-specific structs) defined in module headers with Pimpl implementation
- End applications see clean typed API with both sync (op.Get()) and async (op.Then(callback)) patterns
- Generated code will change structure (models with Pimpl, custom operation classes, interface headers using operations)
- libfirebolt-core will gain ABI stability
- SO_VERSION file will be meaningful for binary compatibility tracking
