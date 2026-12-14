# Design

## Context

The current generator (`scripts/generate_headers.py`) produces a single interface per module (e.g., `IDiscovery`) without versioning. The Discovery module's `watched` action needs an `entityType` parameter added in API version 9.0, which requires ABI compatibility - existing clients must continue working without recompilation. The spec-header-generator spec already defines versioned interface requirements, but the generator implementation does not yet support them.

The existing codebase has:
- `generate_headers.py` that parses YAML specs and generates C++ headers
- Single interface per module: `IDiscovery`, `Discovery`, `GetDiscoveryHandle()`
- Single .cpp file per module: `src/core/Discovery.cpp`
- Model types without versioning: `WatchedParams`

## Goals / Non-Goals

**Goals:**
- Implement versioned interface generation in the generator, scoped to Discovery module only
- Generate V1 and V2 interfaces for Discovery with proper inheritance
- Generate versioned model types with C++ inheritance (WatchedParamsV2 extends WatchedParamsV1)
- Generate separate .cpp files per version
- Maintain backward compatibility for existing V1 clients
- Enable pattern for future modules to add versioning

**Non-Goals:**
- Full general-purpose versioned interface support for all modules (Discovery only in this change)
- Builder pattern (DiscoveryBuilder::CreateV1) - using handle functions instead
- Nested directory structure for .cpp files (using flat: src/core/DiscoveryV1.cpp)
- Versioned result models or payload models (not needed for Discovery)

## Decisions

### Version Tag Format
**Decision:** Use `version: V2` tag format for actions, types, and parameters.

**Rationale:** The versioned-interface-builder spec uses V1, V2 notation. This separates interface-level versioning from Firebolt surface versioning (9.0). V2 is clearer than "9.0" for interface inheritance purposes.

**Alternatives considered:**
- Use API version "9.0" directly: Would conflate surface version with interface version
- Use semantic versioning: Overkill for interface-level versioning

### Method Versioning Strategy
**Decision:** When an action has a version tag > baseline, generate the method with a version suffix (e.g., `WatchedV2()`).

**Rationale:** Simple and explicit. The spec says "breaking changes use new method names" - adding a parameter is a breaking change for the interface, so a new method name is appropriate. V2 interface inherits the original `Watched()` from V1, so both methods are available.

**Alternatives considered:**
- Overload the same method: Would break ABI due to vtable changes
- Use optional parameter with default: Would require all clients to recompile

### Model Type Inheritance
**Decision:** Use C++ inheritance for versioned model types (WatchedParamsV2 extends WatchedParamsV1).

**Rationale:** Efficient and clean. The write/read methods in V2 can call the parent's write/read first, then handle V2-specific fields. This avoids code duplication while maintaining ABI stability.

**Alternatives considered:**
- Explicitly list all properties: Would duplicate code, harder to maintain
- No inheritance, separate structs: Would break type compatibility

### Interface Inheritance
**Decision:** Use cumulative inheritance for interfaces (IDiscoveryV2 extends IDiscoveryV1).

**Rationale:** V2 interface automatically gets all V1 methods. Clients using V2 can call both `Watched()` (inherited) and `WatchedV2()` (new). This matches the versioned-interface-builder spec requirement.

### Implementation Inheritance
**Decision:** Use cumulative inheritance for implementations (DiscoveryV2 extends DiscoveryV1).

**Rationale:** V2 implementation inherits V1's method implementations. Only V2-specific methods need to be implemented in DiscoveryV2. This minimizes code duplication.

### Handle Functions vs Builder Pattern
**Decision:** Generate handle functions (GetDiscoveryV1Handle, GetDiscoveryV2Handle) instead of builder pattern.

**Rationale:** Simpler and matches existing pattern (GetDiscoveryHandle). The versioned-interface-builder spec mentions both, but handle functions are sufficient for this scoped change.

**Alternatives considered:**
- Builder pattern (DiscoveryBuilder::CreateV1): More complex, not needed for this scope

### File Structure
**Decision:** Generate flat .cpp files (src/core/DiscoveryV1.cpp, src/core/DiscoveryV2.cpp).

**Rationale:** Simpler than nested structure (src/core/discovery/src/DiscoveryV1.cpp). The spec mentions nested structure but flat is acceptable and easier to manage for this initial implementation.

**Alternatives considered:**
- Nested src/core/<module>/src/ structure: More complex, not required for this scope

## Risks / Trade-offs

### Risk: Versioning logic is Discovery-specific
**Mitigation:** Keep the implementation modular so it can be generalized to other modules in future changes. Add comments indicating where generalization would happen.

### Risk: C++ inheritance for model types may not work for all cases
**Mitigation:** This approach works for additive changes (new fields). For breaking changes that remove fields, a different strategy would be needed. Document this limitation.

### Trade-off: Scope limited to Discovery
**Rationale:** Implementing full general-purpose versioning for all modules is a larger effort. Scoping to Discovery allows validation of the pattern before expanding.

### Risk: SO version increment affects entire core surface
**Mitigation:** This is intentional - adding a new interface version is an ABI change for the core surface. Document that clients must relink.

## Open Questions

None
