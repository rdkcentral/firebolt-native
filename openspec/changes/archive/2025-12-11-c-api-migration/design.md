# Design

## Context

The current Firebolt SDK uses header-only C++ templates (e.g., `FireboltOperation<T>`) and CRTP-based model structs (e.g., `ClosedCaptionsSettings : public FireboltModel<ClosedCaptionsSettings>`). These are defined in public headers and compiled into user applications, causing ABI breakage when:
- New methods are added to API interfaces (vtable layout changes)
- New fields are added to model structs (struct layout changes)
- Template implementations change

The FireboltClient and transport interfaces are already in shared libraries but use C++ types (`std::function`, `std::string`) in their vtables, which are not ABI-stable across compilers.

No existing applications use this library yet, so we have freedom to redesign without backward compatibility constraints.

## Goals / Non-Goals

**Goals:**
- Provide ABI-stable C API that works across different compilers and library versions
- Enable header regeneration from OpenSpec specs without breaking existing applications
- Support custom extension libraries (NRDP, Larboard) as separate .so files
- Reuse existing C++ implementation (no rewrite)
- Reuse existing OpenSpec specs and test generation
- Follow standard C naming conventions (lowercase with underscores)

**Non-Goals:**
- Changing existing C++ header-only API (it remains functional)
- Removing CRTP/FireboltModel pattern (used internally in implementation)
- Changing OpenSpec spec format
- Modifying existing C++ test generation

## Decisions

### 1. C API Structure: Opaque Handles + C Structs

**Decision**: Use opaque handles (uint64_t) at API boundary, with C structs for bulk data access.

**Rationale**: 
- Opaque handles (uint64_t) are maximally ABI-stable
- C structs with fixed layout allow ergonomic field access
- Internal implementation can use existing CRTP/FireboltModel
- Adding fields to internal structs doesn't break C struct if handled carefully

**Alternatives considered**:
- Pure opaque handles with accessor functions only: Too verbose, loses C struct syntax
- C structs for everything: Fixed-size arrays waste space, complex nested structs are painful
- COM-style interfaces: Overkill, more boilerplate than needed

### 2. Naming Convention: Lowercase with Underscores

**Decision**: Use `firebolt_<module>_<action>` pattern, with `_t` suffix for typedefs.

**Rationale**:
- Follows POSIX/Unix C conventions (pthread, OpenSSL, GLib)
- Clear hierarchical organization
- Industry-standard pattern

**Examples**:
```c
firebolt_client_handle_t
firebolt_client_create()
firebolt_accessibility_get_closed_captions_settings()
firebolt_closed_captions_settings_t
```

### 3. Handle Management: Global Maps (Initial)

**Decision**: Start with global `std::unordered_map<uint64_t, T>` for handle-to-object mapping.

**Rationale**:
- Simple implementation to start
- Sufficient for initial use
- Can upgrade to generational handle pool if needed

**Alternatives considered**:
- Thread-local maps: More complex, not needed initially
- Generational handle pool: Over-engineering for now

### 4. Event Callbacks: Include `cancelled` Parameter

**Decision**: Event callbacks receive `(const Struct* data, bool cancelled, void* user_data)`.

**Rationale**:
- Explicit about cancellation state
- Allows sending final state even when cancelled
- Consistent with original design

### 5. Mixed Model Representation: C Structs for Simple, Handles for Complex

**Decision**: Use C structs for models with only primitive fields, opaque handles for models with arrays/nested structs.

**Rationale**:
- Best of both worlds
- Simple types use efficient C structs
- Complex types use flexible opaque handles
- Generator can decide automatically based on field types

**Example**:
```c
// Simple - C struct
typedef struct {
    bool enabled;
    double rate;
    bool navigation_hints;
} firebolt_voice_guidance_settings_t;

// Complex - opaque handle
typedef uint64_t firebolt_closed_captions_settings_handle_t;
```

### 6. Generator Architecture: Separate Generators with Shared Utilities

**Decision**: Create separate C API generator (`generate_c_headers.py`) with shared utilities extracted into `openspec_utils.py`.

**Rationale**:
- Clear separation of concerns - each generator has single responsibility
- Easier to maintain - changes to C++ generation don't affect C API generation
- Independent evolution - can add C API features without touching C++ generator
- Less complex code - no mode switching or conditional logic
- Better testing - can test each generator independently

**Architecture**:
```
scripts/
├── generate_headers.py          (existing C++ generator)
├── generate_c_headers.py       (new C API generator)
└── openspec_utils.py           (new shared utilities)
```

**Shared utilities** (`openspec_utils.py`):
- Spec parsing (`parse_spec_file`)
- Type mapping (`map_type`, `map_result_type`)
- Identifier sanitization (`sanitize_identifier`)
- Platform filtering (`filter_by_platform`)
- Enum detection (`is_enum_type`, `is_enum_numeric`)
- Constraint formatting (`format_constraint`)

**C++ generator** (`generate_headers.py`):
- Imports shared utilities
- Generates C++ headers and tests
- Focuses on C++-specific concerns (templates, std::optional, etc.)

**C API generator** (`generate_c_headers.py`):
- Imports shared utilities
- Generates C headers with standard naming
- Generates C implementation wrappers
- Focuses on C-specific concerns (opaque handles, C structs, extern "C")

**Output structure**:
```
# C++ generation (existing)
generate_headers.py --spec-dir specs/api/core --output-dir include/firebolt/core

# C API generation (new)
generate_c_headers.py --spec-dir specs/api/core --output-dir include/firebolt/c --impl-dir src/c
```

### 7. Library Architecture: C Wrappers Over C++ Implementation

**Decision**: Create `libfirebolt-c.so` that wraps existing `libfirebolt-core-client.so`.

**Rationale**:
- No rewrite of existing C++ code
- C++ implementation stays in its library
- C wrappers are thin bridge layer
- Can evolve C++ independently

**Architecture**:
```
C API (libfirebolt-c.so)
    ↓ (wraps)
C++ Implementation (libfirebolt-core-client.so)
```

## Risks / Trade-offs

### Risk: Fixed-size C Struct Arrays May Truncate Data

**Mitigation**: Document max array sizes in headers. For models that may grow beyond limits, use opaque handles instead of C structs.

### Risk: Global Handle Maps Not Thread-Safe

**Mitigation**: Initial implementation assumes single-threaded usage. Upgrade to thread-local or mutex-protected maps if threading is needed.

### Risk: Memory Leaks if Users Forget to Call *_destroy()

**Mitigation**: Clear documentation of ownership rules. Consider RAII C++ wrapper library in future.

### Trade-off: C Struct Fixed Arrays Waste Memory

**Mitigation**: Only use C structs for models where field counts are predictable and bounded. Use opaque handles for unbounded data.

### Trade-off: Two APIs to Maintain (C++ and C)

**Mitigation**: C++ API is header-only, no maintenance burden. C++ can eventually be deprecated once C API is proven.

## Migration Plan

### Phase 1: Add C API Headers (Non-Breaking)
- Create `include/firebolt/c/` directory
- Create C-style headers with standard naming
- Keep existing C++ headers unchanged
- No code changes, just new headers

### Phase 2: Implement C Wrappers
- Create `src/c/` directory
- Implement wrapper functions that bridge to C++ implementation
- Add handle management with global maps
- Build as `libfirebolt-c.so`

### Phase 3: Extend Header Generator
- Add `--c-api` flag to generator
- Generate C headers with C structs and function declarations
- Generate C implementation with wrapper functions
- Keep existing C++ generation unchanged

### Phase 4: Update CMake Build
- Add `src/c/CMakeLists.txt`
- Build `libfirebolt-c.so`
- Install C headers to `include/firebolt/c/`

### Phase 5: Add C Tests
- Create `tests/c/` directory
- Add C test files
- Reuse test logic from existing C++ tests

### Phase 6: Documentation
- Add README in `include/firebolt/c/`
- Document C API usage
- Document migration from C++ to C

### Phase 7: Deprecate C++ API (Future)
- Add deprecation notices to C++ headers
- Document C API as recommended approach
- Keep C++ headers for backward compatibility

## Open Questions

None at this time. The design is sufficiently detailed to proceed with implementation.
