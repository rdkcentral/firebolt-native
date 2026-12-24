# Tasks

## 1. Common Meta Specification

- [x] 1.1 Author `_meta/common` spec delta at `openspec/changes/meta-specs/specs/_meta/common/spec.md` covering Pimpl/ABI, header hygiene, transport injection, no-templates, operation/subscription patterns, testing baseline, and file conventions; verify each requirement has SHALL text and at least one scenario
- [x] 1.2 Write `openspec/specs/_meta/common/README.md` explaining purpose, contents, and how surfaces consume it; verify it mirrors the `_meta/crypto/README.md` structure
- [x] 1.3 Write `openspec/specs/_meta/common/patterns.md` with reference implementations for Pimpl, transport injection, and operation/subscription patterns drawn from existing core and crypto code; verify examples compile-conceptually against real headers
- [x] 1.4 Write `openspec/specs/_meta/common/CHECKLIST.md` with review items mapped to each `_meta/common` requirement; verify every requirement name appears in the checklist

## 2. Core Meta Specification

- [x] 2.1 Author `_meta/core` spec delta at `openspec/changes/meta-specs/specs/_meta/core/spec.md` covering module/interface structure, common and custom operation types, subscription wrappers, JSON-RPC conventions, and spec-frontmatter format; verify each requirement has SHALL text and scenarios
- [x] 2.2 Write `openspec/specs/_meta/core/README.md`, `patterns.md` (module structure, operation types, subscription wrappers with examples from Device.h/VideoOutput.h/Accessibility.h), and `CHECKLIST.md`; verify checklist maps to every `_meta/core` requirement
- [x] 2.3 Verify `_meta/core` spec-frontmatter requirement matches the actual YAML schema consumed by `scripts/generate_headers.py` (module, version, platform, types, properties, actions, events); verify by comparing against `openspec/specs/api/core/device/spec.md` frontmatter
- [x] 2.4 Author `openspec/specs/_meta/core/generation.md` — normative frontmatter→C++ mapping extracted from `scripts/generate_headers.py` semantics (type map, versioning, naming, platform filtering, `$ref` resolution) reconciled with current Pimpl-era header conventions; verify it explicitly lists legacy-generator divergences

## 3. Crypto Meta Specification Reorganization

- [x] 3.1 Author `_meta/crypto` delta removing requirements now owned by `_meta/common` (Pimpl, no-templates) with Reason/Migration pointers; verify delta validates via `openspec validate meta-specs --strict`
- [x] 3.2 Audit `openspec/specs/_meta/crypto/*.md` companion docs for content duplicated by `_meta/common` (Pimpl guidance in `patterns.md`, template prohibition); trim or cross-reference rather than duplicate; verify no normative contradiction remains
- [x] 3.3 Update `openspec/specs/_meta/crypto/README.md` to state it contains only crypto-specific deltas and point to `_meta/common` for shared standards; verify links resolve

## 4. ABI Rulebook Adoption (non-conflicting subset)

- [x] 4.1 Copy `ABI.md` and `C++ABI.md` drafts into `openspec/specs/_meta/common/` as normative reference rulebooks; verify files present (note: referenced `C_ABI.md`, `PROTO_WIRE.md`, `abitest/` tools do not exist in repo — recorded as gap)
- [x] 4.2 Add `_meta/common` spec requirements for ABI change classification, deprecation/removal policy, public-interface doc rules (@since/@brief/@param/@retval), ABI verification gates, and project ABI policy file (`LOCAL_ABI.md`); verify each has SHALL text and scenarios
- [x] 4.3 Update `_meta/common/CHECKLIST.md` and `README.md` to cover the new ABI governance requirements and list the rulebooks; verify checklist items cite rule IDs
- [x] 4.4 Explicitly defer to later discussion: revision-interface versioning model (`IFoo2`/`dynamic_cast`) vs. SO_VERSION regeneration, and `std::`-types-in-boundary policy (ABI-CPP22–30, open point OP5)

## 5. Integration Verification

- [x] 5.1 Run `openspec validate meta-specs --strict` and fix any violations; verify exit code 0
- [x] 5.2 Cross-check coverage: every requirement in `_meta/common` and `_meta/core` specs is represented in at least one companion doc or checklist; verify by manual review
- [x] 5.3 Confirm no runtime files were modified (`git status` shows only `openspec/` changes); verify output
