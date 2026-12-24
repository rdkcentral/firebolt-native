# Native Surface Implementation Review Checklist

Use when reviewing `firebolt::core` or `firebolt::extension` module code.
Items map to `_meta/core` requirements; shared items (Pimpl, header hygiene,
transport injection, testing) are covered by `_meta/common/CHECKLIST.md` —
run both.

## Module Structure

- [ ] Module lives in `firebolt::<surface>::<module>` (lowercase) namespace.
- [ ] Header exposes `I<Module>` interface, `<Module>` implementation, and
      `Get<Module>Handle(client)` accessor.
- [ ] `<Module>` implementation uses Pimpl; `Impl` holds `FireboltClient*`
      (pointer, not reference).
- [ ] `Get<Module>Handle` resolves the per-client instance through the
      `FireboltClient` interface registry — no module-owned static map.

## Operation Types

- [ ] Primitive return types use common operations from
      `firebolt::common::operations` — no per-module duplicates.
- [ ] Struct return types have a custom operation class in the module header,
      Pimpl'd, implemented in the module `.cpp`.
- [ ] Custom operation `Impl` parses JSON-RPC string responses, checks for an
      `error` field, and returns the typed struct on success.
- [ ] No JSON parsing or `nlohmann` types appear in public headers.

## Subscription Types

- [ ] Primitive-payload events return common subscription types.
- [ ] Struct-payload events return a typed subscription wrapper declared in
      the module header with `OnEvent(std::function<void(const T&, bool)>)`.
- [ ] Wrapper `Impl` contains the `FireboltSubscription`, typed callback
      storage, and JSON parse helper.

## Wire Conventions

- [ ] JSON-RPC method strings equal `<module>.<action>` from spec frontmatter.
- [ ] JSON-RPC event strings equal `<module>.on<Event>` from spec frontmatter.
- [ ] C++ method names follow the module's established casing convention.

## Generation Input

- [ ] Every public method/event/type traces to a `spec.md` frontmatter entry
      in `openspec/specs/api/<surface>/<module>/spec.md`.
- [ ] Frontmatter remains the authoritative source — generated and
      hand-written artifacts agree with it.
- [ ] Field→C++ mapping follows `generation.md` (type map, naming rules,
      version suffixes, platform filtering, op/subscription selection).
- [ ] No legacy `FireboltModel`/`FireboltOperation<T>`/`*Request` shapes —
      see the divergence table in `generation.md`.
