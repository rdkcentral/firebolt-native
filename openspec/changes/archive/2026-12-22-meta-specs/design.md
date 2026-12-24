# Design

## Context

See proposal.md for motivation. Current state: `_meta/crypto/` already demonstrates the target pattern — a normative `spec.md` (9 requirements), per-pattern reference docs (`patterns.md`, `operations.md`, `shared-buffer.md`, `versioning.md`, `errors.md`), and a `CHECKLIST.md` mapping review items to requirements. `scripts/generate_headers.py` (~3,300 lines Python + Jinja2) encodes core-surface standards as template logic and is the bottleneck the `unified-client-llm-generation` change replaces. Core has no `_meta` directory at all; its standards exist only implicitly in the Python generator and in the post-Pimpl code.

## Goals / Non-Goals

**Goals:**
- Extract cross-surface standards into `_meta/common` so crypto, core, and future extension libraries share one normative source
- Author `_meta/core` covering module structure, operation/subscription types, JSON-RPC conventions, and the spec-frontmatter generation format
- Reorganize `_meta/crypto` to contain only crypto-specific deltas
- Produce companion docs (`patterns.md`, `CHECKLIST.md`) per surface, matching the crypto precedent

**Non-Goals:**
- No runtime code, build system, or public API changes
- No authoring of `_meta/extension` (deferred to the extensions change)
- No changes to `api/*` capability specs (API surface is unchanged)
- No generation tooling — that is `unified-client-llm-generation`

## Decisions

### Decision 1: `_meta/<surface>/` layout mirrors `_meta/crypto/`
Each surface directory contains `spec.md` (normative requirements with scenarios), `README.md` (how to use), `patterns.md`/topic reference docs, and `CHECKLIST.md` (review items mapped to requirements). Rationale: crypto proves the format; consistency lets agents and reviewers navigate any surface identically. Alternative considered: a single flat `_meta/spec.md` — rejected because surface deltas would tangle and crypto's structure would need rewriting.

### Decision 2: Common vs. surface split follows the "skeleton vs. dialect" boundary
`_meta/common` owns what every surface must do identically: Pimpl/ABI, header hygiene, transport injection, no-templates-at-boundary, operation/subscription lifecycle, testing baseline, file conventions. `_meta/<surface>` owns protocol dialect: wire format, client shape, versioning mechanism, error model, type system, naming. Rationale: the divergences found during exploration (crypto's suffixed-version interfaces vs. core's per-surface SO_VERSION; crypto's error enum vs. core's error strings) are legitimate surface choices — common spec states principles, surfaces pick mechanisms. Alternative considered: forcing convergence (e.g., crypto adopts SO_VERSION) — rejected as unneeded rework; recorded as an open question below.

### Decision 3: Meta specs are normative OpenSpec capabilities
`_meta/common` and `_meta/core` are registered capability paths (`openspec/specs/_meta/...`), authored via spec deltas like any other capability. Rationale: they are durable system behavior ("how client libraries must be built"), reviewable and versioned alongside API specs; `_meta/crypto` is already registered this way. Companion docs (`patterns.md`, `CHECKLIST.md`) are supporting files, not spec artifacts — they live beside the specs and are maintained by tasks, not by the delta mechanism.

### Decision 4: `_meta/crypto` keeps crypto-only requirements
Only requirements that duplicate cross-surface standards are removed (Pimpl, no-templates); crypto retains its operation-subclass pattern, SharedBuffer, versioned error enum, suffixed-version header organization, interface retrieval, and protobuf adapter requirements — these encode crypto's dialect. Rationale: minimal diff; the crypto spec stays self-contained for its surface while deferring shared rules upward.

## Risks / Trade-offs

- [Risk] Common spec becomes a grab-bag of vague principles → Mitigation: every requirement is normative SHALL with testable scenarios, same bar as `_meta/crypto/spec.md`
- [Risk] Surface specs and common spec drift apart (e.g., core invents a pattern common should own) → Mitigation: CHECKLIST.md per surface cross-references common requirement names; review catches duplication
- [Risk] Two sources of truth during transition (crypto spec still contains moved requirements until sync) → Mitigation: the delta REMOVED entries name the `_meta/common` successor explicitly

## Migration Plan

1. Author `_meta/common/spec.md` delta and `_meta/core/spec.md` delta
2. Author `_meta/crypto` delta removing duplicated requirements
3. Write companion docs for `common/` and `core/`; trim crypto docs that duplicate common material (keep crypto examples)
4. Sync all three capabilities to main specs on archive
5. Rollback: specs are additive documentation; deleting the `_meta/common` and `_meta/core` spec dirs and reverting the crypto delta restores prior state

## Open Questions

- Should versioning and error models eventually converge across surfaces (e.g., crypto adopts SO_VERSION, core adopts typed errors)? Deferrable — surfaces may legitimately differ; revisit if consumer confusion emerges.
