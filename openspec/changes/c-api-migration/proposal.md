# Proposal

## Why

The current Firebolt SDK uses header-only C++ templates and CRTP-based model structs, which breaks ABI compatibility when headers are regenerated from updated OpenSpec specs. This prevents distributing the SDK as a stable binary library and requires application recompilation when API methods or model fields are added. We need an ABI-stable C API that allows header regeneration without breaking existing applications, while enabling custom extension libraries (NRDP, Larboard) to be distributed as separate .so files.

## What Changes

- Add C-style API headers alongside existing C++ headers (non-breaking)
- Implement C wrapper library (`libfirebolt-c.so`) that bridges to existing C++ implementation
- Create separate C API generator (`generate_c_headers.py`) that produces C headers and wrapper implementations
- Extract shared utilities from existing generator into `openspec_utils.py` for reuse
- Update CMake build system to compile and install C library
- Add C API tests alongside existing C++ tests
- Document C API usage and migration path

**No breaking changes**: Existing C++ headers remain functional during migration.

## Capabilities

### New Capabilities

- `c-api`: ABI-stable C API for Firebolt SDK that provides C-style functions, opaque handles, and C structs for model data, enabling binary compatibility across library updates and supporting custom extension plugins.

### Modified Capabilities

None. This is a pure addition - existing C++ API behavior remains unchanged.

## Impact

- **New directories**: `include/firebolt/c/`, `src/c/`, `tests/c/`
- **New library**: `libfirebolt-c.so` (depends on existing `libfirebolt-core-client.so` and `libfirebolt-common.so`)
- **New generator**: `generate_c_headers.py` for C API generation
- **Shared utilities**: `openspec_utils.py` extracted from existing generator for reuse
- **Existing generator**: `generate_headers.py` refactored to use shared utilities (no functional changes)
- **Build system**: Add `src/c/CMakeLists.txt` to CMake configuration
- **Existing code**: No changes required - C++ headers and implementation remain unchanged
- **Specs**: No changes - existing OpenSpec specs are reused without modification
