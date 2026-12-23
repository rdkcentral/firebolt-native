# Firebolt Common Implementation Standards

This directory contains the **cross-surface meta-specification** for all
Firebolt client libraries (core, crypto, and future extension libraries). It
defines the architectural standards every surface shares — not any surface's
API or wire protocol (those live in `openspec/specs/api/<surface>/` and
`openspec/specs/_meta/<surface>/`), but *how* implementations must be
structured to remain ABI-stable, testable, and consistent.

## Contents

| File | Purpose |
|------|---------|
| `spec.md` | The normative requirements (13 standards) |
| `CHECKLIST.md` | Code-review checklist covering all requirements |
| `patterns.md` | Reference implementations: Pimpl, transport injection, operation/subscription patterns |
| `ABI.md` | Cross-language ABI rulebook (draft v0.2): compatibility contract, change classification, deprecation, doc rules, verification gates |
| `C++ABI.md` | C++ ABI rulebook (draft v0.3): vtable/revision rules, 33 boundary rules, caller build settings |

## How Surfaces Use This

1. **Before writing client code on any surface**, read `spec.md` — every
   requirement is normative (SHALL).
2. **During implementation**, consult `patterns.md` for the pattern you are
   applying, then the surface's own `_meta/<surface>/` docs for dialect
   specifics (wire format, client shape, versioning, errors).
3. **During code review**, walk `CHECKLIST.md` — every item maps to a spec
   requirement, and surface checklists should reference these items rather
   than restate them.

## Standards at a Glance

- **Pimpl / ABI**: public headers expose only `struct Impl;` +
  `std::unique_ptr<Impl>`; implementation details never cross the boundary.
- **Header hygiene**: no STL containers or third-party headers in public
  headers.
- **Transport injection**: transports are constructor-injected; clients never
  construct or discover them.
- **No templates at the boundary**: concrete typed classes, stable ABI.
- **Operation pattern**: every request returns an operation object with async
  callback + sync wait-with-timeout + error channel.
- **Subscription pattern**: every event returns a subscription object with
  explicit unsubscribe and destruction cleanup.
- **Testing**: unit tests per public class via mock transport.
- **Conventions**: license header, naming, formatting.

## Surface Meta-Specs

| Surface | Location | Owns |
|---------|----------|------|
| core | `_meta/core/` | module structure, operation/subscription types, JSON-RPC conventions, generation format |
| crypto | `_meta/crypto/` | operation subclasses, SharedBuffer, versioned errors, suffixed versioning |
| extension | (deferred) | extension library structure |
