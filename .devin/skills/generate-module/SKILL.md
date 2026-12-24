---
name: generate-module
description: Generate or regenerate a Firebolt C++ client module (header, implementation, unit tests) from its OpenSpec spec frontmatter using the _meta standards. Works for both native surfaces — core (`firebolt::core`) and extension (`firebolt::extension`). Use when the user wants to generate, regenerate, or review a module's C++ artifacts, or says "generate module", "regen <module>", or "generate-module".
license: MIT
---

# Generate Module

Generate C++ client artifacts for one module from its spec frontmatter, guided
by the `_meta` standards and exemplar modules — not from template code.

## Surface

Every module belongs to one native surface, `<surface>` ∈ {`core`,
`extension`}. Determine it from the user's request or the spec path
(`openspec/specs/api/<surface>/<module>/spec.md`); default to `core` when
unspecified. The surface selects:

| | `core` | `extension` |
|---|--------|-------------|
| Spec path | `openspec/specs/api/core/<module>/spec.md` | `openspec/specs/api/extension/<module>/spec.md` |
| Namespace | `firebolt::core::<module>` | `firebolt::extension::<module>` |
| Header | `include/firebolt/core/<Module>.h` | `include/firebolt/extension/<module>/<Module>.h` |
| Impl | `src/core/<Module>.cpp` (flat) | `src/extension/<module>/<Module>.cpp` (per-module dir) |
| Library target | `firebolt-core` (shared by all core modules) | `firebolt-<module>` (one `.so` per extension) |
| Build option | always built | `FIREBOLT_BUILD_<MODULE>` (default OFF) |
| SO_VERSION | `src/core/SO_VERSION` | `src/extension/<module>/SO_VERSION` |
| Unit test | part of `firebolt_core_unit_tests` | own `firebolt_<module>_unit_tests` target |

## Inputs (read ALL before writing anything)

1. **Module spec**: `openspec/specs/api/<surface>/<module>/spec.md` — the YAML
   frontmatter between the `---` markers is the authoritative surface
   declaration (`module`, `platform`, `baseline`, `types`, `properties`,
   `actions`, `events`).
2. **`_meta/common`**: `openspec/specs/_meta/common/spec.md`, `patterns.md`,
   `ABI.md`, `CHECKLIST.md` — Pimpl rules, doc rules, ABI constraints.
3. **`_meta/core`**: `openspec/specs/_meta/core/spec.md`, `generation.md`,
   `patterns.md`, `CHECKLIST.md` — the normative field→C++ mapping
   (type map, naming rules, versioning, op/subscription selection,
   wire-name conventions). `generation.md` wins over any legacy output.
4. **Exemplar module**: one known-good hand-written module for the same
   surface and shapes the spec uses — e.g. `include/firebolt/core/Device.h` +
   `src/core/Device.cpp` (struct ops/subs, V2 versioning),
   `include/firebolt/core/Lifecycle2.h` + `src/core/Lifecycle2.cpp`
   (simple property+event module), `include/firebolt/core/Shared.h`
   (shared types/enums). For `extension`, use
   `include/firebolt/extension/nrdp/NRDP.h` + `src/extension/nrdp/NRDP.cpp`
   (struct ops/subs) or `include/firebolt/extension/larboard/Larboard.h` +
   `src/extension/larboard/Larboard.cpp` (primitive op only).

## Workflow

1. Parse the spec frontmatter. Apply platform filtering (skip `web` items;
   per-item `platform` overrides module `platform`) and versioning rules
   (`I<Module>V2` cumulative interfaces, `V2` method suffixes, derived
   `*ParamsV2` structs) per `generation.md` §3–§4.
2. Write the module header at the surface path above: module-local types with
   `write`/`read`, custom `<Type>Operation` / `<Type>Subscription` Pimpl
   wrappers for struct payloads, `I<Module>` interface, `<Module>` impl
   class, `Get<Module>Handle(client)` accessor delegating to
   `client.GetInterface`. Follow the naming table in `generation.md` §6
   exactly (first-upper-rest-lower is deliberate ABI).
3. Write the implementation at the surface path above: `Impl` holds
   `core::FireboltClient*`; methods call `Send("<module>.<action>",
   paramsJson)` / `Subscribe("<module>.on<Event>", ...)`; operation `Impl`s
   check the JSON-RPC `error` field before parsing payloads. No JSON logic in
   headers beyond `write`/`read` declarations.

   Payload parsing conventions (established by the Accessibility pilot):
   - Include `<firebolt/common/detail/Payload.h>` and unwrap every message
     with `common::detail::ExtractPayload(json)` before reading fields —
     it strips the JSON-RPC `result`/`params` envelope and a single-key
     `{"value": X}` wrapper. Struct payloads then go through
     `FireboltObject::fromString(node.dump())` + the struct's `read()`.
   - `Subscribe` listeners receive the **full JSON-RPC message string**.
     `EventRegistry` signals cancellation by invoking the listener with an
     **empty string** — every event lambda must check `message.empty()`
     first and call the user listener with `cancelled=true` (and a
     default-constructed payload), otherwise parse and call with
     `cancelled=false`.
   - `.cpp` files need their own `using common::<OpType>;` declarations —
     header usings do not propagate.
   - Primitive payloads inside `{"value": X}` or bare scalars both occur;
     parse defensively (boolean → `node.get<bool>()` or `node["value"]`).
4. Write/refresh unit tests as `tests/unit/test_unit_<module>.cpp` using
   `tests/unit/test_helpers.h` (`firebolt::test::MockTextTransport` +
   `WaitFor`), covering sync/async/error/unsubscribe/timeout paths per the
   `_meta/common` testing baseline. See any existing `test_unit_*.cpp` for the
   established patterns (auto-responder for sync `Get`, `OnError` must be
   registered before `Then` since dispatch happens inside `Then`). For
   `extension` modules the test file is excluded from the core unit-test
   binary and wired to its own `firebolt_<module>_unit_tests` target in
   `tests/unit/CMakeLists.txt` (gated on `FIREBOLT_BUILD_<MODULE>`).
5. **Verify deterministically** — generation is not done until all gates pass:
   - Coverage: `python3 scripts/verify_spec_coverage.py --spec
     openspec/specs/api/<surface>/<module>/spec.md --header
     <header-path> --impl <impl-path>` (the script is surface-agnostic).
   - Build: `ninja -C build-local firebolt-core` for core; for extension
     modules configure with `-DFIREBOLT_BUILD_<MODULE>=ON` and build
     `firebolt-<module>` (eyil builds additionally inside Docker per repo
     docs). To compile-check a scratch/pilot file whose header is not yet
     installed, mirror it under `<scratch>/inc/firebolt/<surface-path>/`
     and pass `-I<scratch>/inc` before `-Iinclude` — the `.cpp`'s
     `#include` will otherwise resolve to the stale installed header.
   - ABI: no new public-header dependencies; Pimpl intact; bump the
     surface's `SO_VERSION` file only when the public surface actually
     changes.
6. Review the diff as a normal code change. Generated code is committed
   source; regeneration is deliberate, never a build step.

## Rules

- Never replicate legacy `FireboltModel` / `FireboltOperation<T>` /
  `*Request` shapes — see the divergence table in `generation.md` §10.
- Every public method/event/type must trace to a frontmatter entry; if the
  spec lacks something the API needs, fix the spec, not the generator.
- New API shapes (shared buffers, typed error enums, etc.) are handled by
  applying the relevant `_meta` standards — do not add template/generator
  code for them.
- Extension modules are standalone shared libraries: do not add them to
  `firebolt-core`, and do not reference module-local symbols across
  extension boundaries.
