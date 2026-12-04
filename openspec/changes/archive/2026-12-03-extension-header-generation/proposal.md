# Proposal

## Why

Porting layers need to extend the Firebolt Core client with additional module interfaces (NRDP and Larboard) that are not part of the standard core API surface. These extensions should be header-only, follow the same patterns as core modules, and be includeable by porting layer C++ projects without conflicting with the main module paths.

## What Changes

- Modify `scripts/generate_headers.py` to accept an `--extension` flag
- When `--extension` is set, generator reads from `openspec/specs/api/extension/` and outputs to `include/firebolt/extension/<Module>/<module>.h`
- Use namespace `firebolt::extension::<module_lower>` for extension modules
- Create OpenSpec spec files for NRDP and Larboard modules in `openspec/specs/api/extension/`
- Generate integration tests for extension modules
- Maintain identical interface/implementation/getter pattern as core modules
- Add CMake install rules for extension headers with build flags (e.g., `-DFIREBOLT_INSTALL_NRDP=ON`, `-DFIREBOLT_INSTALL_LARBOARD=ON`) to install to `/usr/local/include/firebolt/extension/`

## Capabilities

### New Capabilities

- `api/extension/nrdp`: Network device information and diagnostics APIs, including ESN retrieval, network interface enumeration, interface configuration/statistics/details queries, and interface status/config/details change events
- `api/extension/larboard`: YouTube certification scope information API

### Modified Capabilities

- `spec-header-generator`: Add extension generation capability with `--extension` flag to output headers to different paths and use extension namespace

## Impact

- Generator script: Add `--extension` flag and conditional logic for output paths and namespaces
- Spec structure: New `openspec/specs/api/extension/` directory with NRDP and Larboard spec files
- Generated headers: New `include/firebolt/extension/` directory with nested module structure
- Tests: New integration tests following pattern `test_extension_<module>.cpp`
- CMake build system: Add install rules with build flags to selectively install extension headers to system paths
- Porting layers: Can include extension headers via `#include <firebolt/extension/<Module>/<module>.h>` to extend Firebolt Core client
