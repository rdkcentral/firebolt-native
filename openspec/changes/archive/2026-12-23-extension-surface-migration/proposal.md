# Proposal

## Why

The NRDP and Larboard extension libraries still target the legacy client API (`Send<T>`, `Subscribe<T>`, `client.GetInterface<T>()`, `FireboltModel<T>`, `FireboltOperation<T>`) that the unified-client and Pimpl migrations removed from core. They are gated behind `FIREBOLT_BUILD_EXTENSIONS` (default OFF) because they no longer compile, are built as a single combined `firebolt-extensions` library, and are excluded from the spec-driven generation pipeline. This change migrates both extensions onto the current `FireboltClient`, splits them into independent shared objects, and extends the meta-spec generation workflow to the extension surface — unblocking removal of `FireboltModel.h` (pimpl-binary-compatibility task 8.7).

## What Changes

- **BREAKING**: NRDP and Larboard become two separate shared libraries (`firebolt-nrdp`, `firebolt-larboard`), each built and installed independently via `FIREBOLT_BUILD_NRDP` / `FIREBOLT_BUILD_LARBOARD` (both default OFF). The combined `firebolt-extensions` target and `FIREBOLT_BUILD_EXTENSIONS` option are removed.
- **BREAKING**: Extension public headers move to per-module directories with capitalized filenames: `include/firebolt/extension/nrdp/NRDP.h` and `include/firebolt/extension/larboard/Larboard.h`.
- **BREAKING**: Extension module APIs adopt the current core conventions — plain structs with `write`/`read` (no `FireboltModel` CRTP), untyped `FireboltOperation` wrapped in typed `<Type>Operation`/`<Type>Subscription` Pimpl wrappers, and `Get<Module>Handle(client)` accessors.
- `FireboltClient` gains a client-owned interface registry (`GetInterface<T>`); all module instances (core and extension) are owned by the client and destroyed with it, eliminating the per-module static `unordered_map<FireboltClient*, ...>` handle caches and their dangling-pointer hazard. All 21 core `Get<Module>Handle` implementations migrate to the registry.
- Extension modules join the spec-driven generation pipeline: the `generate-module` skill and `verify_spec_coverage.py` learn the `extension` surface; `_meta` standards are generalized to cover `firebolt::extension::<module>` namespaces and `api/extension/<module>` spec paths.
- The legacy Python header generator (`scripts/generate_headers.py`, `generate-extensions` target) is retired — it has no remaining consumers once extensions move to the skill pipeline.
- Per-extension `SO_VERSION` files under `src/extension/<module>/` drive each library's `VERSION`/`SOVERSION`.

## Capabilities

### New Capabilities

- `extension-build`: Build, packaging, and install contract for extension surfaces — independent per-extension shared libraries, opt-in CMake options, per-module source/header layout, per-extension SO versioning, and header/library install rules.

### Modified Capabilities

- `_meta/core`: Module structure, spec-frontmatter location, and generation-mapping requirements generalized from core-only to all native surfaces (core + extension), including the `firebolt::extension::<module>` namespace and `Get<Module>Handle` via the client interface registry.
- `api-header-client`: Adds the client-owned interface registry requirement (`FireboltClient::GetInterface<T>` caching module instances for the client's lifetime).
- `spec-header-generator`: Removes all requirements describing the retired Python generator; retains the meta-spec-driven generation and deterministic-verification requirements, which are surface-generic.
- `surface-so-versioning`: Rewords generator-flag requirements to the regeneration workflow (generate-module skill + deliberate regeneration) now that the Python generator is retired.

## Impact

- **Code**: `include/firebolt/extension/**` (rewritten headers), `src/extension/**` (restructured into `nrdp/` and `larboard/` per-module dirs), `src/core/*.cpp` (21 `Get<Module>Handle` migrations), `include/firebolt/core/FireboltClient.h` + `src/core/FireboltClient.cpp` (interface registry), top-level and `src/extension` CMake files, `tests/unit` + `tests/integration` extension tests.
- **Specs/tooling**: `openspec/specs/_meta/core/`, `scripts/verify_spec_coverage.py`, `.devin/skills/generate-module/` (+ `.github` mirror), `scripts/generate_headers.py` (deleted).
- **ABI**: `libfirebolt-core` gains a public method → `src/core/SO_VERSION` bump; extension libraries are new versioned surfaces.
- **Sequencing**: High overlap with in-flight `pimpl-binary-compatibility` (touches all core module `.cpp` files); should land after it archives or rebase accordingly. Unblocks its task 8.7 (`FireboltModel.h` removal).
- **Docs**: `docs/index.md`, `README.md`, `LOCAL_ABI.md` references to extension build/generation update.
