# Tasks

## 1. Preconditions and Client Interface Registry

- [x] 1.1 Confirm `pimpl-binary-compatibility` has archived (or rebase this work onto its latest state); verify `git log` shows the change archived and core module `.cpp` files are stable — pimpl still in-flight; building on its latest working-tree state per design Decision 6
- [x] 1.2 Add `FireboltClient::GetInterface(interfaceType, factory)` (non-template per `_meta/common` no-templates rule) with a mutex-guarded `unordered_map<type_index, shared_ptr<void>>` in `FireboltClient::Impl`; verify it compiles into `libfirebolt-core` and bump `src/core/SO_VERSION` per `_meta/common` ABI rules — built `libfirebolt-core.so.5.0.0` in Docker
- [x] 1.3 Add unit tests covering registry semantics — same client returns same instance, different clients get distinct instances, instances are destroyed with the client, concurrent calls create exactly one instance; verify tests pass — `tests/unit/test_unit_client.cpp`, 4/4 pass
- [x] 1.4 Migrate all 21 core `Get<Module>Handle` implementations from static `unordered_map<FireboltClient*, ...>` caches to `client.GetInterface` delegation; verify `ninja -C build-local firebolt-core` builds and all existing `tests/unit/test_unit_*.cpp` pass unchanged — 22 sites swept, `firebolt-core` + all 64 unit tests pass in Docker eyil build

## 2. NRDP Extension Module

- [x] 2.1 Rewrite `include/firebolt/extension/nrdp/NRDP.h` to core idioms: plain structs with `write`/`read` (no `FireboltModel`), `StringOperation` for `esn`, custom `<Type>Operation` wrappers for `interfaces`/`interfaceConfig`/`interfaceStatistics`/`interfaceDetails`, typed subscription wrappers for the three events, `GetNRDPHandle` delegating to `client.GetInterface<INRDP>`; verify header compiles standalone
- [x] 2.2 Rewrite `src/extension/nrdp/NRDP.cpp` with Pimpl `Impl` holding `core::FireboltClient*`, `Send("nrdp.<action>", paramsJson)` / `Subscribe("nrdp.on<Event>", ...)` calls, `ExtractPayload` + `FireboltObject` parsing, and empty-string cancellation handling in every event lambda; verify implementation compiles
- [x] 2.3 Add `tests/unit/test_unit_nrdp.cpp` using `MockTextTransport` covering sync/async/error/unsubscribe paths per `_meta/common` testing baseline; verify tests pass
- [x] 2.4 Update `tests/integration/test_extension_nrdp.cpp` to the new header path and API; verify it builds and passes against the mock WebSocket server

## 3. Larboard Extension Module

- [x] 3.1 Rewrite `include/firebolt/extension/larboard/Larboard.h` to core idioms: `certScope` returns `StringOperation`, `GetLarboardHandle` via `client.GetInterface<ILarboard>`; verify header compiles standalone
- [x] 3.2 Rewrite `src/extension/larboard/Larboard.cpp` with Pimpl `Impl` and `Send("larboard.certScope", "{}")`; verify implementation compiles
- [x] 3.3 Add `tests/unit/test_unit_larboard.cpp` covering sync/async/error paths; verify tests pass
- [x] 3.4 Update `tests/integration/test_extension_larboard.cpp` to the new header path and API; verify it builds and passes

## 4. Extension Build System

- [x] 4.1 Restructure `src/extension/` into `src/extension/nrdp/` and `src/extension/larboard/` per-module dirs, each with `CMakeLists.txt` (`add_library(firebolt-<module> SHARED ...)`, PUBLIC link `firebolt-core` + `firebolt-common`, VERSION/SOVERSION from per-module `SO_VERSION`); remove the combined `firebolt-extensions` target, `src/extension/CMakeLists.txt` glob, and `FIREBOLT_BUILD_EXTENSIONS` option; verify no stale references remain (`grep -r FIREBOLT_BUILD_EXTENSIONS .`)
- [x] 4.2 Add top-level `FIREBOLT_BUILD_NRDP` / `FIREBOLT_BUILD_LARBOARD` options (default OFF) with conditional `add_subdirectory`; verify default configure creates no extension targets and each option independently adds only its own target
- [x] 4.3 Update install rules: `FIREBOLT_INSTALL_NRDP` / `FIREBOLT_INSTALL_LARBOARD` install the module's headers from `include/firebolt/extension/<module>/`, and install the shared library when the module is built; verify with a `cmake --install` dry run or DESTDIR install for each flag combination
- [x] 4.4 Update `tests/integration/CMakeLists.txt` extension test wiring (currently commented `foreach(module nrdp larboard)`) to the new targets; verify integration tests build when extensions are enabled

## 5. Generation Pipeline for Extension Surface

- [x] 5.1 Audit `.devin/skills/generate-module/SKILL.md`, the `.github` mirror, and `scripts/verify_spec_coverage.py` for hardcoded `api/core` / `include/firebolt/core` / `src/core` paths; parameterize a `surface` input (`core`|`extension`) covering spec path, header path, impl path, and namespace; verify the skill produces correct paths for both surfaces
- [x] 5.2 Update `_meta/core` guidance docs (`generation.md`, `patterns.md`, `CHECKLIST.md` as needed) to state native-surface generalization: `firebolt::<surface>::<module>` namespaces, `api/<surface>/<module>` spec paths, extension per-module dirs, and registry-backed `Get<Module>Handle`; verify docs are consistent with the `_meta/core` spec delta
- [x] 5.3 Run the generate-module workflow for NRDP and Larboard and `verify_spec_coverage.py` against `openspec/specs/api/extension/{nrdp,larboard}/spec.md`; verify coverage passes and generated output matches (or intentionally supersedes) the hand-written modules from groups 2–3
- [x] 5.4 Sync the `.github/skills/generate-module` mirror with `.devin/skills/generate-module`; verify both copies are identical

## 6. Retire Legacy Generator and Docs

- [x] 6.1 Delete `scripts/generate_headers.py` and the `generate-extensions` custom target; verify `grep -rn "generate_headers\|generate-extensions" CMakeLists.txt src/ scripts/` returns no live references and the default build configures cleanly
- [x] 6.2 Update `docs/index.md`, `README.md`, and `LOCAL_ABI.md` extension sections for the new header paths, per-extension libraries, build options, and skill-based generation; verify documented commands/paths exist
- [x] 6.3 Run full verification: default configure+build, `FIREBOLT_BUILD_NRDP=ON`, `FIREBOLT_BUILD_LARBOARD=ON`, and both; run unit + integration suites for each configuration; verify all pass

## Workflow follow-up

- After this change archives, unblock and complete `pimpl-binary-compatibility` task 8.7 (remove `include/firebolt/common/FireboltModel.h` and `FireboltOperation<T>` remnants) in that change or a follow-up.
- Archive the change after the project's review requirements are satisfied.
