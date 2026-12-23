# Proposal

## Why

Implementation standards for Firebolt client surfaces currently live in two inconsistent places: `_meta/crypto/` documents them as reviewable specs for crypto, while `scripts/generate_headers.py` (~3,300 lines of Python + Jinja2) encodes them as template logic for core. Every new API shape or pattern (Pimpl migration, custom operation/subscription types, crypto's buffer transport) forces template surgery in the Python generator, and surfaces the Python cannot express (crypto) end up hand-written with no shared rules. Codifying standards as per-surface meta-specs lets any implementer — human or agent — produce consistent, ABI-safe code.

## What Changes

- Add `_meta/common` capability: cross-surface implementation standards shared by crypto, core, and future extension libraries — Pimpl/ABI stability, public-header hygiene (no STL containers or third-party headers), transport injection at construction, no templates at the library boundary, operation/subscription lifecycle pattern, testing baseline, and file/license conventions
- Add `_meta/core` capability: core-surface standards — module/interface structure, common and custom operation types, subscription wrappers, JSON-RPC method conventions, and the spec-frontmatter format consumed by generation
- Trim `_meta/crypto` to surface-specific deltas: standards that apply to all surfaces move up to `_meta/common`; crypto keeps only what is unique (operation subclasses, SharedBuffer, versioned error enum, suffixed interface versioning)
- Author companion reference docs alongside each meta spec (`patterns.md`, `CHECKLIST.md`) following the `_meta/crypto/` precedent
- No runtime code changes; this change produces specifications and reference documentation only

## Capabilities

### New Capabilities

- `_meta/common`: Cross-surface implementation standards for Firebolt client libraries (Pimpl/ABI, header hygiene, transport injection, operation/subscription patterns, testing baseline)
- `_meta/core`: Core-surface implementation standards (module structure, operation and subscription types, JSON-RPC conventions, generation input format)

### Modified Capabilities

- `_meta/crypto`: Requirements that duplicate cross-surface standards are removed or narrowed to crypto-specific deltas now owned by `_meta/common`

## Impact

- `openspec/specs/_meta/` gains `common/` and `core/` directories; `_meta/crypto/` is reorganized
- Downstream consumers: the `unified-client-llm-generation` change uses these standards for generation rules; a future extensions change reuses `_meta/common`
- No source code, build system, or public API changes
