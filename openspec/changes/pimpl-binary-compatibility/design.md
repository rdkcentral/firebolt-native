# Design

## Context

The current implementation exposes private members, template implementations, and third-party dependencies in public headers. This prevents binary compatibility — any change to these details breaks ABI, requiring consumer recompilation. The project is transitioning from header-only distribution to compiled shared libraries for partner distribution.

Current state:
- FireboltClient.h exposes m_transport, m_mutex, m_pendingRequests, m_eventRegistry, and other private members
- Template methods Send<T> and Subscribe<T> are implemented in headers
- Standard library containers (std::unordered_map, std::mutex) and third-party dependencies (nlohmann/json) are included in headers
- Module classes like Discovery, Device, Lifecycle use reference members (FireboltClient& m_client)
- Some implementations are inline (e.g., Lifecycle)
- Generated models use FireboltModel<T> CRTP with read/write methods for JSON handling

The surface-so-versioning spec already provides SO_VERSION infrastructure for tracking ABI changes.

## Goals / Non-Goals

**Goals:**
- Enable binary compatibility across library versions for libfirebolt-core, libfirebolt-secure-client, and extension libraries
- Hide all implementation details from public headers using Pimpl pattern
- Remove template-based API entirely — no templates at library boundary
- Provide typed consumer API through generated headers that bridge string-based library to model accessors
- Remove FireboltModel<T> CRTP — models use Pimpl with typed accessor methods instead

**Non-Goals:**
- Changing the transport interface (IFireboltTextTransport remains pure virtual)
- Changing the SO_VERSION infrastructure (already exists)
- Keeping any templated code in the public API

## Decisions

### Decision 1: Classic Pimpl with std::unique_ptr<Impl>

**Choice:** Use std::unique_ptr<Impl> to hide implementation in all public classes.

**Rationale:**
- Provides complete ABI stability — Impl can change freely without affecting header
- Unique_ptr has minimal overhead (one pointer) and automatic memory management
- Standard pattern well-understood by C++ developers
- Compatible with move semantics (no copy, move is cheap)

**Alternatives considered:**
- Shared pointer: Would allow multiple ownership but adds unnecessary reference counting overhead
- Raw pointer with manual delete: Error-prone, no RAII benefits
- Opaque pointer (void*): Type-unsafe, harder to maintain

### Decision 2: Custom operation types instead of generic FireboltOperation

**Choice:** Create custom operation types for each return type (BoolOperation, StringOperation, AdvertisingIdOperation, etc.) instead of a generic templated FireboltOperation.

**Rationale:**
- Provides type-safe API at compile time without templates
- Common operations (bool, string, int, double, uint64_t) reused across modules via libfirebolt-common
- Custom operations (module-specific structs) defined in module headers with Pimpl implementation
- Sync API returns typed value directly (op.Get() returns bool, not string)
- Async API provides typed callback (op.Then([](bool) {...}))
- All operation types follow Pimpl pattern for ABI stability
- Library remains string-based internally, consumers see typed API

**Alternatives considered:**
- Generic FireboltOperation returning string: Consumers must parse JSON themselves
- Generated async wrapper methods: Adds extra layer without clear benefit
- Type erasure with std::any: Complex and error-prone

### Decision 3: FireboltSubscription uses Pimpl with ISubscriptionState interface

**Choice:** Convert FireboltSubscription to use Pimpl pattern with ISubscriptionState interface, similar to FireboltOperation.

**Rationale:**
- Provides consistency with the Operation pattern across the codebase
- Enables binary compatibility by hiding EventRegistry and other implementation details
- Allows typed subscription wrappers (BoolSubscription, StringSubscription, etc.) for type-safe event callbacks
- Matches the spec requirement for ISubscriptionState from libfirebolt-common.so
- Move implementation to .cpp to hide dependencies from public headers

**Alternatives considered:**
- Keep FireboltSubscription header-only: Would expose EventRegistry and break ABI stability
- No typed subscription wrappers: Consumers must parse JSON themselves for event data
- Keep subscription mechanism separate from operations: Inconsistent API design

### Decision 4: FireboltObject uses Pimpl with no templates

**Choice:** Convert FireboltObject to use Pimpl pattern with explicit type overloads instead of templates, hiding nlohmann::json implementation.

**Rationale:**
- No templates at library boundary for ABI stability
- Explicit overloads for commonly used types (string, int32_t, uint32_t, int64_t, uint64_t, bool, double, vector<string>)
- Supports nested objects via getObject() and setObject()
- Implementation (nlohmann::json) hidden in Impl struct
- Maintains same read()/write() pattern used by hand-written models

**Alternatives considered:**
- Keep template methods in header: Would expose template ABI issues
- Keep nlohmann::json in header: Would expose third-party dependency
- Use type erasure: Complex and error-prone

### Decision 5: Remove FireboltResult<T> or make non-templated

**Choice:** Consumers parse JSON-RPC error format directly from string response.

**Rationale:**
- JSON-RPC already defines error format (error field vs result field)
- Simpler API surface — fewer types to maintain
- Consumers have full control over error handling strategy
- Avoids another template in public API

**Alternatives considered:**
- Keep FireboltResult<T> non-templated wrapping string: Adds indirection without clear benefit
- Create custom error enum: Would duplicate JSON-RPC error structure

### Decision 6: Replace reference members with pointers in Impl

**Choice:** Module classes (Discovery, Device, etc.) use FireboltClient* in Impl instead of FireboltClient&.

**Rationale:**
- References cannot be reseated and have ABI restrictions
- Pointers are more flexible for Pimpl pattern
- Reference semantics preserved at API boundary (constructor takes reference, stored as pointer)

**Alternatives considered:**
- Keep reference in Impl: Complicates Pimpl initialization and has ABI constraints
- Use shared_ptr: Adds unnecessary reference counting for non-owning reference

### Decision 7: Remove FireboltModel<T> CRTP and use Pimpl with typed accessors

**Choice:** Remove FireboltModel<T> CRTP entirely. Generated models (LifecycleState, DeviceInfo, etc.) use Pimpl pattern with public typed accessor methods (getState(), setState(), etc.).

**Rationale:**
- No templates at library boundary — true ABI stability
- Models are compiled into the library with opaque implementation
- Existing read()/write() methods are reused internally for JSON handling
- Public API provides clean typed accessors (e.g., state.getState())
- JSON handling is internal to the library — consumers never see it
- Versioning strategy (Discovery, DiscoveryV2) handles model evolution without ABI breaks

**Alternatives considered:**
- Keep FireboltModel<T> CRTP in headers: Would reintroduce template ABI issues
- Models in headers with versioning only: Still has ABI risks from CRTP base changes, STL version differences
- No models at all (raw JSON to consumers): Loses type safety and encapsulation

### Decision 8: Generated models use Pimpl with typed accessor methods

**Choice:** Modify spec-header-generator to produce Pimpl-compatible model headers with typed accessor methods and separate .cpp files containing Impl structs.

**Rationale:**
- Generated models follow the same Pimpl pattern as hand-written classes
- Headers declare struct Impl; and std::unique_ptr<Impl>
- Headers contain public typed accessor methods (getState(), setState(), etc.)
- .cpp files contain Impl struct with field storage and read()/write() methods for internal JSON handling
- Generated interface headers (Lifecycle.h, Discovery.h) use custom operation types
- Consistent architecture across generated and hand-written code

**Alternatives considered:**
- Keep generated models header-only with CRTP: Would violate Pimpl pattern and reintroduce template ABI issues
- Manual conversion of generated code: Error-prone and not scalable
- Generate only headers, no .cpp: Would require consumers to compile templates

### Decision 9: Update code generators for Pimpl models with accessors

**Status: SUPERSEDED** — generation strategy moved to `meta-specs` (`_meta/common` + `_meta/core` standards) and `unified-client-llm-generation` (meta-spec-driven agent generation + deterministic verification). The Pimpl targets described below remain the requirement; only the mechanism (Python template updates) changed. Retained for rationale.

**Choice:** Modify spec-header-generator to produce Pimpl-compatible model headers with typed accessor methods and separate .cpp files containing Impl structs.

**Rationale:**
- Generated models follow the same Pimpl pattern as hand-written classes
- Headers declare struct Impl; and std::unique_ptr<Impl>
- Headers contain public typed accessor methods (getState(), setState(), etc.)
- .cpp files contain Impl struct with field storage and read()/write() methods for internal JSON handling
- Generated interface headers (Lifecycle.h, Discovery.h) use custom operation types
- Consistent architecture across generated and hand-written code

**Alternatives considered:**
- Keep generated models header-only with CRTP: Would violate Pimpl pattern and reintroduce template ABI issues
- Manual conversion of generated code: Error-prone and not scalable
- Generate only headers, no .cpp: Would require consumers to compile templates

### Decision 10: Common vs custom operation types organization

**Choice:** Common operation types (bool, string, int, double, uint64_t) in libfirebolt-common; custom operation types (module-specific structs) in module headers.

**Rationale:**
- Reduces code duplication across modules for common types
- Common operations reused via libfirebolt-common (include/firebolt/common/operations/)
- Custom operations stay with their module headers (AdvertisingIdOperation in Advertising.h)
- Both follow Pimpl pattern with implementation in .cpp files
- Clear separation: library provides common types, modules provide their specific types

**Alternatives considered:**
- All operations in module headers: Would duplicate code for common types
- All operations in common library: Would require exposing module-specific structs in common library
- Single generic operation with type erasure: Loses type safety

## Risks / Trade-offs

### Risk 1: Consumer migration complexity

**Risk:** Breaking API change from `Send<ModelType>(...)` to `Send(...)` + `model.fromString(...)` requires consumer code updates.

**Mitigation:**
- No active users yet (explicitly stated), so migration cost is low
- Provide clear migration guide in documentation
- Consider providing compatibility shim layer if needed later

### Risk 2: Performance overhead from extra indirection

**Risk:** Pimpl adds one pointer dereference and potential cache miss.

**Mitigation:**
- Overhead is minimal (one pointer, one heap allocation)
- Indirection only at API boundary, not in hot paths
- Binary compatibility benefit outweighs minor performance cost

### Risk 3: Increased code complexity

**Risk:** Pimpl pattern adds boilerplate (Impl struct, forward declarations, .cpp files).

**Mitigation:**
- Pattern is consistent across all classes
- Code generators handle generated code
- Long-term maintainability improves with ABI stability

### Risk 4: Debugging complexity

**Risk:** Implementation hidden in .cpp makes debugging harder (symbols not in header).

**Mitigation:**
- Debug symbols included in shared library
- Source-level debugging still possible with proper build setup
- Clear separation of interface and implementation is a feature, not a bug

### Trade-off: Generated headers vs direct string API

**Trade-off:** Generated headers add an abstraction layer (string → model conversion), but provide clean typed API to end applications.

**Rationale:** The trade-off is acceptable because:
- End applications see clean typed API (state.getState()) without JSON details
- Library remains string-based for maximum ABI stability
- Generated headers are versioned alongside the library (Discovery, DiscoveryV2)
- Code generator handles the conversion automatically
- Binary compatibility is the highest priority for library distribution

## Migration Plan

### Phase 1: Core infrastructure (no consumer impact)

1. Update FireboltOperation to non-templated version returning std::string
2. Update FireboltClient with Pimpl pattern
3. Move template implementations to .cpp
4. Update libfirebolt-common if needed (IOperationState, EventRegistry)
5. Increment SO_VERSION for libfirebolt-core

### Phase 2: Common operation types (no consumer impact)

1. Create BoolOperation with Pimpl pattern in libfirebolt-common
2. Create StringOperation with Pimpl pattern in libfirebolt-common
3. Create IntOperation with Pimpl pattern in libfirebolt-common
4. Create DoubleOperation with Pimpl pattern in libfirebolt-common
5. Create UInt64Operation with Pimpl pattern in libfirebolt-common
6. Build libfirebolt-common and verify operation types compile

### Phase 2b: Common subscription types (no consumer impact)

1. Create ISubscriptionState interface in libfirebolt-common
2. Create BoolSubscription with Pimpl pattern in libfirebolt-common
3. Create StringSubscription with Pimpl pattern in libfirebolt-common
4. Convert FireboltSubscription to Pimpl using ISubscriptionState
5. Move FireboltSubscription implementation to .cpp
6. Build libfirebolt-common and verify subscription types compile

### Phase 2c: Common JSON utility types (no consumer impact)

1. Convert FireboltObject to use Pimpl pattern with Impl struct
2. Remove template methods from FireboltObject, use explicit type overloads
3. Hide nlohmann::json in FireboltObject::Impl
4. Add explicit overloads for: string, int32_t, uint32_t, int64_t, uint64_t, bool, double, vector<string>
5. Support nested objects via getObject() and setObject()
6. Update all .cpp files to use new explicit overloads instead of .get<T>()
7. Build libfirebolt-common and verify FireboltObject compiles

### Phase 3: Module classes and models (breaking change)

1. Convert Discovery, Device, and other module classes to Pimpl
2. Replace reference members with pointers in Impl
3. Move inline implementations to .cpp files
4. Create custom operation types in module headers (AdvertisingIdOperation in Advertising.h, etc.)
5. Update module methods to return custom operation types
6. Convert FireboltSubscription to Pimpl using ISubscriptionState
7. Create typed subscription wrappers (BoolSubscription, StringSubscription, etc.)
8. Convert generated models to Pimpl with typed accessor methods
9. Remove FireboltModel<T> CRTP base class entirely
10. Convert FireboltObject to Pimpl with no templates (explicit overloads)
11. Update all .cpp files to use FireboltObject explicit overloads instead of .get<T>()
12. Update code generator to produce Pimpl models with accessors
13. Update code generator to produce custom operation classes
14. Update code generator to produce interface headers that use custom operations
15. Regenerate all interfaces and models

### Phase 4: Code generator and regeneration

1. Update code generator to produce Pimpl models with typed accessors
2. Update code generator to produce interface headers that call client.Send() and convert string to model
3. Regenerate all interfaces and models
4. Build libfirebolt-core with regenerated code and verify no errors

### Rollback Strategy

- Keep git history for pre-Pimpl state
- Tag release before migration
- If issues arise, can revert to header-only version
- Since no active users, rollback cost is acceptable

## Open Questions

None — all design decisions are resolved and can be implemented without further specification changes.
