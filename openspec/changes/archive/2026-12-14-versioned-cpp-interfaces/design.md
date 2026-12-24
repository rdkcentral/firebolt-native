# Design

## Context

The current header-only implementation pattern in `scripts/generate_headers.py` generates all method implementations inline in headers. This creates ABI stability risks: any change to method implementations requires all consumers to recompile. The project currently has 13 core modules and 2 extensions (Larboard, NRDP) with this pattern.

The build system uses a monolithic `src/core/client/CMakeLists.txt` for the core client library. Extensions are generated with an `--extension` flag but share the same header-only pattern.

## Goals / Non-Goals

**Goals:**
- Enable ABI stability across interface versions by separating implementations into .cpp files
- Support versioned interfaces (V1, V2, etc.) with builder pattern for version selection
- Implement per-surface SO versioning (core, larboard, nrdp) with auto-increment
- Move model serialization from headers to .cpp for ABI safety
- Restructure build system with per-module CMake libraries

**Non-Goals:**
- Dynamic loading of extensions at runtime (extensions are statically linked libraries)
- Automatic header regeneration on build (manual regeneration with SO version increment)
- Cross-language bindings (C++ only)
- Backward compatibility with existing header-only pattern (breaking change, but no consumers yet)

## Decisions

### Version Naming Strategy

**Decision:** Use simple major version identifiers (V1, V2, V3) without semantic versioning.

**Rationale:** Semantic versioning adds complexity for little benefit in this context. Major version bumps indicate ABI-breaking changes, which is the primary concern. Minor/patch versions don't apply to interface stability.

**Alternatives considered:**
- Semantic versioning (V1.0.0, V1.1.0): Rejected - overkill for interface versioning
- Year-based (V2024, V2025): Rejected - doesn't convey compatibility information

### Spec Format for Versioning

**Decision:** Use `baseline` field with default V1, and optional `version` tags on methods and types. Linear `extends` chains for model versioning.

**Rationale:** Baseline provides a clear default (all existing specs are V1). Version tags allow explicit assignment. Linear extends chains simplify inheritance logic and avoid diamond inheritance problems.

**Alternatives considered:**
- Interface-level grouping (separate V1/V2 blocks in spec): Rejected - more verbose, harder to maintain
- Method-level only (no baseline): Rejected - requires tagging every method for baseline case

### Method Versioning Approach

**Decision:** New method names with version suffix (e.g., `GetHdr()` in V1, `GetHdrV2()` in V2) instead of overriding with different return types.

**Rationale:** C++ doesn't allow covariant return types for the same method signature in inheritance chains. New method names avoid this limitation and make version dependencies explicit.

**Alternatives considered:**
- Override with different return type: Rejected - not allowed in C++ inheritance
- Keep same method name, change parameter types: Rejected - still breaks ABI

### Implementation Class Inheritance

**Decision:** Implementation classes inherit to avoid duplication (DeviceImplV2 extends DeviceImplV1).

**Rationale:** Reduces code duplication when V2 only adds methods. Inheritance is safe because V2's interface already extends V1's interface.

**Alternatives considered:**
- Independent implementations with duplication: Rejected - maintenance burden
- Composition instead of inheritance: Rejected - adds complexity without clear benefit

### Model Serialization Placement

**Decision:** Move model write/read implementations to .cpp files, keep declarations in headers.

**Rationale:** Serialization logic can change without breaking ABI if implementations are in .cpp. Keeping declarations in headers maintains the public API.

**Alternatives considered:**
- Keep everything in headers: Rejected - defeats ABI stability goal
- Move models entirely to .cpp: Rejected - consumers need model definitions for type safety

### Model Versioning Strategy

**Decision:** Create new versioned structs when ABI-breaking changes occur. Use explicit field listing in spec with linear extends chains.

**Rationale:** ABI safety requires new types when struct layout changes. Explicit field listing in spec makes changes obvious. Linear extends simplifies generator logic.

**Alternatives considered:**
- Reuse same struct for backward-compatible additions: Rejected - still ABI risk due to layout changes
- Implicit field inheritance in spec: Rejected - harder to understand what each version contains

### Enum Versioning Strategy

**Decision:** Create new versioned enums when values are added or removed.

**Rationale:** Adding enum values can break ABI if the underlying type size changes or if code switches on all values. New versioned enums provide clear boundaries.

**Alternatives considered:**
- Reuse same enum: Rejected - ABI risk when values change
- Use bit flags instead: Rejected - changes semantics, not just versioning

### SO Version Management

**Decision:** One SO_VERSION file per surface (core, larboard, nrdp). Auto-increment on generator invocation with `--increment-so-version` flag.

**Rationale:** Per-surface versioning allows independent evolution of core and extensions. Auto-increment ensures SO version stays in sync with interface changes.

**Alternatives considered:**
- One SO_VERSION per module: Rejected - too granular, modules within a surface should share version
- Manual SO version management: Rejected - error-prone, automation is safer

### Generator Invocation Model

**Decision:** Per-surface invocation with `--surface` and optional `--extension` flags.

**Rationale:** Allows regenerating only what changed (e.g., just Larboard). Per-surface processing aligns with SO version boundaries.

**Alternatives considered:**
- Single invocation for all surfaces: Rejected - would increment all SO versions unnecessarily
- Per-module invocation: Rejected - too granular, doesn't align with SO version boundaries

### Directory Structure

**Decision:**
```
src/core/
  ├── SO_VERSION
  ├── device/
  │   ├── CMakeLists.txt
  │   └── src/
  │       ├── DeviceV1.cpp
  │       └── DeviceV2.cpp
src/extension/
  ├── larboard/
  │   ├── SO_VERSION
  │   ├── CMakeLists.txt
  │   └── src/
  │       └── LarboardV1.cpp
```

**Rationale:** Per-module directories enable independent library targets. SO_VERSION at surface level for shared versioning.

**Alternatives considered:**
- Flat structure under src/core/: Rejected - harder to scale with many modules
- All .cpp files in module root: Rejected - mixes source and build configuration

## Risks / Trade-offs

### Risk: Spec format complexity increases

**Mitigation:** Provide clear documentation and examples in spec-header-generator spec. Use sensible defaults (baseline: V1) to minimize required changes.

### Risk: Generator complexity increases significantly

**Mitigation:** Incremental implementation with thorough testing. Start with V1-only support, add multi-version after baseline works.

### Risk: Breaking change for any existing consumers

**Mitigation:** Project has no external consumers yet (based on git branch structure). This is the right time to make this change.

### Trade-off: More files to maintain

**Trade-off:** Per-module directories and separate .cpp files increase file count, but this is necessary for ABI stability. CMake structure helps manage complexity.

### Risk: SO version drift if manual edits occur

**Mitigation:** Make SO_VERSION file read-only except through generator. Document that manual edits are unsupported.

## Migration Plan

1. **Phase 1: Update generator**
   - Modify `scripts/generate_headers.py` to support versioning
   - Add baseline and version tag parsing
   - Implement .cpp file generation
   - Add CMakeLists.txt generation
   - Add SO_VERSION auto-increment

2. **Phase 2: Update existing specs**
   - Add `baseline: V1` to all existing spec.md files
   - (Optional) Add explicit `version: V1` tags for clarity
   - No functional changes to spec content

3. **Phase 3: Restructure build system**
   - Create new directory structure
   - Update root CMakeLists.txt to add subdirectories
   - Create initial SO_VERSION files

4. **Phase 4: Regenerate all modules**
   - Run `cmake --build . --target generate-core-headers`
   - Run `cmake --build . --target generate-larboard-headers`
   - Run `cmake --build . --target generate-nrdp-headers`

5. **Phase 5: Cleanup and validation**
   - Remove old inline implementations from headers
   - Verify all tests pass
   - Verify library linking works
   - Update documentation

**Rollback strategy:** Keep git history. If issues arise, revert to pre-change state and reconsider approach.

## Open Questions

None. All design decisions have been resolved through exploration.
