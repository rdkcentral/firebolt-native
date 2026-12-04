# Design

## Context

The current header generator (`scripts/generate_headers.py`) only supports core modules, reading from `openspec/specs/api/core/` and outputting to `include/firebolt/core/` with namespace `firebolt::core::<module>`. Porting layers need to extend the Firebolt Core client with additional modules (NRDP and Larboard) that should not conflict with the core module paths. The generator needs to support an extension mode that changes input/output paths and namespaces while maintaining identical code generation patterns.

## Goals / Non-Goals

**Goals:**
- Enable generation of extension module headers that can be included by porting layers
- Maintain identical interface/implementation/getter pattern between core and extension modules
- Support future addition of more extension modules without further generator changes
- Keep extension headers separate from core headers to avoid path conflicts

**Non-Goals:**
- Changes to the core module generation behavior (must remain backward compatible)
- Support for secure client extensions in this change (deferred to future work)
- Automatic regeneration on build (manual regeneration workflow is retained)

## Decisions

### Use command-line flag for extension mode

**Decision:** Add `--extension` flag to `generate_headers.py` to switch between core and extension generation modes.

**Rationale:** A flag keeps the existing core generation behavior unchanged (backward compatibility) and allows explicit opt-in to extension mode. Alternative approaches considered:
- Separate generator script for extensions: Would duplicate code and maintenance burden
- Detect extension mode from directory structure: Would be implicit and harder to control
- Environment variable: Less discoverable than command-line flag

### Nested directory structure for extension headers

**Decision:** Extension headers use nested structure `include/firebolt/extension/<Module>/<module>.h` (e.g., `include/firebolt/extension/NRDP/nrdp.h`).

**Rationale:** Nested structure allows for future expansion (e.g., adding extension-specific common headers) and provides clear separation from core modules. Alternative considered:
- Flat structure (`include/firebolt/extension/NRDP.h`): Simpler but less flexible for future additions

### Separate spec directory for extensions

**Decision:** Extension specs live in `openspec/specs/api/extension/<module>/spec.md`, separate from core specs in `openspec/specs/api/core/`.

**Rationale:** Clear separation of concerns allows different validation rules or processing for extensions in the future. Core and extension specs are structurally identical but organizationally distinct.

### Extension namespace hierarchy

**Decision:** Extension modules use `firebolt::extension::<module_lower>` namespace (e.g., `firebolt::extension::nrdp`).

**Rationale:** Namespace hierarchy mirrors directory structure and provides clear scoping. Alternative considered:
- Flat namespace (`firebolt::nrdp`): Would conflict if core ever adds an nrdp module

### Inline object definitions in specs

**Decision:** Extension specs use inline object definitions in result/payload/params sections rather than named type references where appropriate.

**Rationale:** Simpler spec structure for these modules, and the generator already handles inline objects correctly. Named types are used only for enums that are reused across multiple APIs.

### Generator conditional logic

**Decision:** Generator uses a single code path with conditional variables for paths and namespaces based on `--extension` flag, rather than duplicating code.

**Rationale:** Minimizes code duplication and maintenance burden. The generation logic (type mapping, model generation, interface generation) is identical between core and extensions; only paths and namespaces differ.

### CMake install with selective build flags

**Decision:** Add CMake options `FIREBOLT_INSTALL_NRDP` and `FIREBOLT_INSTALL_LARBOARD` (default OFF) to control which extension headers are installed to system paths.

**Rationale:** Porting layers typically need only one extension at a time (NRDP OR Larboard, not both). Build flags allow selective installation without requiring manual file management. Alternative considered:
- Always install all extensions: Would install unnecessary headers when only one is needed
- Separate CMake projects: Would duplicate build configuration

## Risks / Trade-offs

### Risk: Generator complexity increases with extension mode

**Mitigation:** Keep conditional logic minimal and well-documented. The only differences are path/namespace variables, not generation logic. Add unit tests for extension mode generation.

### Risk: Path conflicts if core adds module with same name as extension

**Mitigation:** Namespace hierarchy (`firebolt::core::` vs `firebolt::extension::`) prevents conflicts. Directory structure also separates them. This is acceptable as extensions are explicitly opt-in.

### Risk: Future secure client extensions need different generator logic

**Mitigation:** The `--extension` flag can be extended with additional flags (e.g., `--extension --secure`) in future changes without breaking backward compatibility. The current design keeps the extension concept general.

### Trade-off: Manual regeneration workflow retained

**Rationale:** Automatic regeneration on every build would add complexity to the build system and is not needed for the current use case. Manual regeneration when specs change is sufficient and matches the existing core module workflow.
