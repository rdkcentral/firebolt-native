# Firebolt Core Implementation Standards

This directory contains the **native-surface meta-specification** for the
Firebolt client libraries (`firebolt::core` and `firebolt::extension`). It
defines how modules, operation types, subscription wrappers, and JSON-RPC
conventions must be structured — on top of the shared standards in
`_meta/common`.

The project ABI policy file for this surface is `LOCAL_ABI.md` at the
repository root (compatibility window, caller build rules, interface inventory).

The API surface itself lives in `openspec/specs/api/<surface>/<module>/spec.md`
(`core` or `extension`; YAML frontmatter is the generation input). Wire-level
transport rules are in `_meta/common` and `api-header-client`.

## Contents

| File | Purpose |
|------|---------|
| `spec.md` | The normative requirements (6 standards) |
| `CHECKLIST.md` | Code-review checklist covering all requirements |
| `patterns.md` | Reference implementations: module structure, operation types, subscription wrappers |
| `generation.md` | Normative frontmatter→C++ mapping for the LLM-driven generator |

## How to Use

1. **Before writing core module code**, read `spec.md` — every requirement is
   normative (SHALL) — and `_meta/common/spec.md` for shared standards.
2. **During implementation**, consult `patterns.md`; use existing modules
   (`Device`, `VideoOutput`, `Accessibility`) as exemplars.
3. **During code review**, walk `CHECKLIST.md`.

## Standards at a Glance

- **Module structure**: `firebolt::<surface>::<module>` namespace; `I<Module>`
  interface + `<Module>` Pimpl implementation + `Get<Module>Handle(client)`
  backed by the `FireboltClient` interface registry.
- **Operations**: common types (`BoolOperation`, `StringOperation`, etc.) from
  the common runtime (embedded in `libfirebolt-core.so`); custom types for
  module structs in the module header.
- **Subscriptions**: common types for primitive payloads; typed wrappers
  (`VideoResolutionSubscription`, etc.) for struct payloads.
- **Wire names**: methods `<module>.<action>`, events `<module>.on<Event>` —
  matching spec frontmatter exactly.
- **Generation input**: `openspec/specs/api/<surface>/<module>/spec.md`
  frontmatter is authoritative for generated artifacts.
