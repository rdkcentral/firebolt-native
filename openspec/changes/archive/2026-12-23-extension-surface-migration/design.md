# Design

## Context

See proposal.md for motivation. Key facts established during exploration:

- `src/extension/` builds one `firebolt-extensions` SHARED lib globbing `Larboard.cpp` + `NRDP.cpp`, gated by `FIREBOLT_BUILD_EXTENSIONS` (default OFF) — the sources call `Send<T>`, `Subscribe<T>`, and `client.GetInterface<T>()`, none of which exist on the current `core::FireboltClient` (non-template `Send`/`Subscribe` returning/accepting strings, no `GetInterface`). The extension surface does not compile today.
- Extension headers (`include/firebolt/extension/{NRDP,Larboard}/<module>.h`) use legacy shapes: `FireboltModel<T>` CRTP bases, `FireboltOperation`-typed interface methods. Core modules use plain structs with `write`/`read`, typed `<Type>Operation`/`<Type>Subscription` Pimpl wrappers, and `Get<Module>Handle(client)` backed by a per-module `static unordered_map<FireboltClient*, unique_ptr<Impl>>` — 21 modules share this pattern (22 map sites).
- `openspec/specs/versioned-interface-builder/spec.md` already specifies `client.GetInterface<T>()` as the intended interface-registry mechanism — the static maps are the legacy implementation awaiting it.
- `openspec/specs/api/extension/{nrdp,larboard}/spec.md` are frontmatter-only module declarations (same convention as `api/core/*` — 0 requirement blocks is normal); the wire contract does not change, so they need no delta.
- `scripts/generate_headers.py` is retained solely for `--surface extension`; `generate-extensions` CMake target and `FIREBOLT_INSTALL_NRDP`/`FIREBOLT_INSTALL_LARBOARD` (header-only) are its consumers.
- `pimpl-binary-compatibility` is in-flight (139/162 tasks) and modifies `api-header-client` spec + all core module `.cpp` files — high rebase-conflict surface with the core sweep below.

## Goals / Non-Goals

**Goals:**
- Two independent extension shared libraries on the unified `FireboltClient`, each opt-in and installable
- Extension modules generated/verified through the same meta-spec pipeline as core
- Client-owned interface registry eliminating per-module static instance maps (all 21 core modules + 2 extensions)
- Retire the Python header generator and its spec requirements

**Non-Goals:**
- Changing the NRDP/Larboard wire API (methods, events, payloads) — specs unchanged
- Versioned (V2) extension interfaces — both specs are baseline V1; generation rules apply if specs later declare versions
- Migrating crypto client or other non-core/non-extension surfaces
- Fixing `GetXHandle` callers' thread-safety beyond what the registry provides

## Decisions

### Decision 1: Client-owned interface registry via `GetInterface<T>`
`FireboltClient` gains a header-only template `GetInterface<T>(factory)` delegating to a new non-template Impl method. Impl holds `unordered_map<type_index, shared_ptr<void>>` + mutex; instances are owned by the client and destroyed in `~Impl`. `Get<Module>Handle(client)` bodies become one-line delegations:

```cpp
IDevice& GetDeviceHandle(core::FireboltClient& client) {
    return client.GetInterface<IDevice>([&client] {
        return std::shared_ptr<IDevice>(std::make_unique<Device>(client));
    });
}
```

Rationale: matches the already-spec'd `versioned-interface-builder` direction; eliminates the dangling-pointer hazard by construction (registry dies with client); works identically across `.so` boundaries since the registry lives in `libfirebolt-core`. Alternative considered: per-module teardown-hook registration — rejected, keeps 23 static maps and adds API surface for a weaker guarantee.

### Decision 2: Two per-module extension libraries
`src/extension/` becomes a container (no CMakeLists of its own, or a trivial one); `src/extension/nrdp/` and `src/extension/larboard/` each get `CMakeLists.txt`, sources, `SO_VERSION`. Top-level CMakeLists replaces `FIREBOLT_BUILD_EXTENSIONS` with `FIREBOLT_BUILD_NRDP`/`FIREBOLT_BUILD_LARBOARD` (both OFF) and `add_subdirectory`s conditionally. `FIREBOLT_INSTALL_<MODULE>` installs headers always and the library when built. Alternative considered: keep `FIREBOLT_BUILD_EXTENSIONS` as a master switch — rejected, user wants independent build/install per extension.

### Decision 3: Normalize layout to per-module dirs
Headers: `include/firebolt/extension/nrdp/NRDP.h`, `include/firebolt/extension/larboard/Larboard.h` (lowercase dir = namespace segment, capitalized file = module name, room for sibling headers). Sources: `src/extension/<module>/<Module>.cpp`. Namespaces stay `firebolt::extension::<module-lowercase>`. Diverges from core's flat `include/firebolt/core/<Module>.h` deliberately — extensions are pluggable surfaces that may accumulate per-module headers.

### Decision 4: Extend the generation pipeline, retire the Python generator
`generate-module` skill gains a surface parameter (`core`|`extension`): spec path `openspec/specs/api/<surface>/<module>/spec.md`, header path `include/firebolt/<surface-path>/<module>/<Module>.h` (core stays flat `include/firebolt/core/<Module>.h`), impl path `src/<surface>/<module>/<Module>.cpp` for extensions vs `src/core/<Module>.cpp` for core, namespace `firebolt::<surface>::<module>`. `verify_spec_coverage.py` already takes explicit `--spec/--header/--impl` paths — verify it needs no core-path assumptions; parameterize only if it does. `_meta/core` standards are generalized to "native surface" (see specs delta); no separate `_meta/extension` unless generation reveals real divergence. Once extensions generate cleanly, `scripts/generate_headers.py`, the `generate-extensions` target, and `FIREBOLT_BUILD_EXTENSIONS` references are deleted; `spec-header-generator` loses its 21 legacy requirements.

### Decision 5: Rewrite extension modules to core idioms
NRDP: plain structs (drop `FireboltModel`), methods return `StringOperation` (esn) or custom `<Type>Operation` wrappers (`InterfacesOperation` for `vector<Interface>`, `InterfaceConfigResultOperation`, `InterfaceStatisticsResultOperation`, `InterfaceDetailsResultOperation`), events return typed subscription wrappers for the three struct payloads. Larboard: `certScope` → `StringOperation`. Both follow the Accessibility/Device exemplar patterns: `ExtractPayload` unwrap, `FireboltObject::fromString` + `read()`, empty-string cancellation check in every Subscribe lambda. Unit tests via `MockTextTransport` per `_meta/common` baseline; integration tests updated to new header paths.

### Decision 6: Sequence after pimpl-binary-compatibility
The core sweep touches all 21 module `.cpp` files and `FireboltClient` — same files pimpl is actively changing. Land this change after pimpl archives, or structure tasks so the sweep is the last phase and rebases cleanly. `FireboltModel.h` removal (pimpl task 8.7) becomes unblocked by this change's completion, not part of it.

## Risks / Trade-offs

- [Risk] Merge conflicts with in-flight pimpl change → Mitigation: Decision 6 sequencing; sweep is mechanical and last
- [Risk] `GetInterface<T>` type-erasure bugs (wrong cast, double-create) → Mitigation: mutex-guarded map, unit tests for same/different-client/concurrent cases; registry keyed by `type_index` of the interface type
- [Risk] Extension `.so` consumers must now also link `firebolt-core` at runtime → Mitigation: PUBLIC link already required for `FireboltClient&` in headers; install rules ship both
- [Risk] Coverage verifier or skill has hardcoded core paths → Mitigation: first task audits both; parameterize before generating extensions
- [Risk] `spec-header-generator` delta removes requirements another in-flight change also touches → Mitigation: requirement-scoped deltas; conflicts surface at archive/sync
- [Risk] 21-module sweep introduces subtle behavioral drift → Mitigation: mechanical one-pattern replacement; existing unit tests per module are the regression net; no method signatures change

## Migration Plan

1. Land `pimpl-binary-compatibility` (or rebase onto it)
2. Add `GetInterface<T>` registry to `FireboltClient`; bump `src/core/SO_VERSION`
3. Sweep core `Get<Module>Handle` implementations onto the registry
4. Restructure `src/extension/` into per-module dirs; rewrite NRDP/Larboard to core idioms; wire per-extension build/install options
5. Extend skill + coverage verifier for `extension` surface; regenerate/verify both extension modules
6. Retire `generate_headers.py` + `generate-extensions` target; update docs (`docs/index.md`, `README.md`, `LOCAL_ABI.md`)
7. Unblocks pimpl task 8.7 (`FireboltModel.h` removal) as follow-up

Rollback: each phase is independently revertible; extension libs are new targets (old `firebolt-extensions` target deleted in phase 4 — recoverable from git history; pre-release surface).

## Open Questions

- Does `verify_spec_coverage.py` hardcode `api/core`/`include/firebolt/core` paths anywhere beyond its CLI args? Audit in implementation; parameterize only if needed.
- Should `FIREBOLT_BUILD_EXTENSIONS` remain as a deprecated convenience alias for "build all extensions"? Current decision: remove outright (pre-release, two options suffice).
