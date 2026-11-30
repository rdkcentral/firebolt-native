# Design

## Context

The current generator produces incomplete headers: object types (structs) lack CRTP inheritance and serialization methods, method parameters are parsed for signatures but ignored in implementations, and enum serialization is missing. The FireboltModel<T> base class already exists with CRTP support (write/read methods, toString/fromObject), and FireboltObject provides type-safe JSON serialization. The existing Lifecycle.h demonstrates the correct CRTP pattern that should be followed. The generator must be enhanced to produce complete, functional headers that FireboltClient can use for JSON-RPC payload construction and response deserialization.

## Goals / Non-Goals

**Goals:**
- Add CRTP inheritance (`FireboltModel<T>`) to all generated object types
- Generate complete `write()` and `read()` methods for all models with proper field serialization
- Generate request models for methods with parameters following the JSON-RPC spec
- Implement parameter handling in method implementations using request models
- Generate inline enum serialization helpers for header-only support
- Support optional fields correctly in read/write methods

**Non-Goals:**
- Changing the method signatures (keep individual parameters, use request models internally)
- Adding external dependencies to the C++ build (generator runs separately)
- Changing the FireboltModel or FireboltObject base classes
- Auto-generating headers on every build (manual regeneration workflow remains)
- Generating secure path headers (scope remains Core client only)

## Decisions

### Request Model Generation Strategy

For each method with parameters, generate a request model following these rules:
- 0 parameters: Use `FireboltObject{}` directly (no request model)
- 1 primitive parameter: Create `<Method>Params` struct with `value` field (JSON-RPC spec for single primitives)
- 1 complex parameter (object/enum): Create `<Method>Params` struct with named field matching parameter name
- 2+ parameters: Create `<Method>Params` struct with all fields using their parameter names

**Rationale:**
- Single primitive parameters use `value` key per JSON-RPC convention
- Multiple parameters need an object structure to carry all fields
- Request models allow forward scalability if more parameters are added later
- Public visibility allows apps to construct request models manually if needed

**Alternatives considered:**
- Pass parameters directly to Send(): Rejected - no structured payload for JSON-RPC
- Change method signatures to take request models: Rejected - less ergonomic for callers

### Enum Serialization Helpers

Generate inline `toString()` and `fromString()` helper functions in each model that uses enums.

**Rationale:**
- Header-only support requires inline implementation
- Avoids separate .cpp files or external helper libraries
- Duplicated code is acceptable for header-only pattern

**Alternatives considered:**
- Standalone helper functions in namespace: Rejected - requires separate compilation unit
- Static methods on enum class: Rejected - C++ enums cannot have methods without class wrapper

### Optional Field Handling

- Write: Skip fields that are `std::nullopt`
- Read: Check `object.has()` before reading; throw only if required field is missing

**Rationale:**
- Optional fields should not be present in JSON if not provided
- Required fields must be present for correct deserialization
- Graceful handling of missing optional fields matches JSON semantics

**Alternatives considered:**
- Write default values for optional: Rejected - ambiguous between "not provided" and "provided as default"
- Throw on all missing fields: Rejected - too strict for optional fields

### Event Payload Structure

Event callbacks use the `params` field from the JSON-RPC event notification (not `result`).

**Rationale:**
- JSON-RPC event notifications have structure: `{ method: "module.onEvent", params: { ... } }`
- The `params` field contains the event payload data
- Consistent with JSON-RPC 2.0 specification for notifications

### Request Model Visibility

Request models are public (not private to implementation class).

**Rationale:**
- Apps may need to construct request models manually for advanced use cases
- No sensitive implementation details exposed (just data structures)
- Consistent with existing pattern of public model types

## Risks / Trade-offs

**Risk:** Enum identifier collisions when sanitizing wire values
→ **Mitigation:** Use deterministic sanitization rules (replace special chars with underscores, prefix with underscore if starts with digit). Review generated enum identifiers after first run.

**Risk:** Generator may produce invalid C++ for complex nested types
→ **Mitigation:** Test with all 13 modules including complex cases (AdvertisingId with nested enums, metrics methods with multiple parameters). Add unit tests for nested object serialization.

**Risk:** Inline enum helpers may cause code bloat in headers
→ **Mitigation:** Acceptable trade-off for header-only support. If bloat becomes significant, can extract to separate header in future.

**Trade-off:** Request model naming (`<Method>Params`) vs other conventions
→ **Acceptance:** `<Method>Params` is clear and consistent with purpose. Alternative like `<Method>Request` would also be acceptable but `<Method>Params` was chosen.

**Trade-off:** Duplicated enum helper code across models
→ **Acceptance:** Header-only requirement justifies duplication. If duplication becomes problematic, can refactor to shared inline helpers in future.

## Migration Plan

This is a generator enhancement with no existing implementation to migrate. The adoption plan is:

1. Update generator script (`scripts/generate_headers.py`) with CRTP and parameter handling logic
2. Regenerate all 13 module headers with enhanced generator
3. Verify generated headers compile and existing tests pass
4. Review generated headers against Lifecycle.h pattern for consistency
5. Commit updated generator and regenerated headers

**Rollback strategy:**
- Previous generator and headers are in version control
- If issues arise, revert to previous generator commit
- Regenerate headers with previous version if needed

## Open Questions

None - the design is complete and addresses all requirements from the proposal.
