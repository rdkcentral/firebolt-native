# Proposal

## Why

The secure path duplicates the entire client: `FireboltSecureClient` re-implements the same JSON-RPC response routing, subscription lifecycle, and event delivery as `FireboltClient`, differing only in protobuf envelope framing — and it would require duplicating all ~20 module interface headers under `firebolt/secure/core/`. Meanwhile the Python header generator cannot express API shapes beyond the JSON-RPC module pattern (crypto is already hand-written) and the `pimpl-binary-compatibility` change requires growing it further for Pimpl models. A single transport-polymorphic client plus meta-spec-driven generation removes both duplication and the generator bottleneck.

## What Changes

- **BREAKING**: `FireboltClient` gains a constructor accepting `IFireboltBufferTransport`; the protobuf envelope codec (`EnvelopeWrapper`) moves inside the client implementation so secure transports work through the same `Send`/`Subscribe` string interface
- **BREAKING**: Remove the `firebolt/secure/core/` interface tree and `FireboltSecureClient`; secure becomes a transport detail, not a parallel API surface. Module interfaces exist once under `firebolt/core/`
- Revise `api-header-client` spec: replace `FireboltSecureClient`, dual interface trees, and per-path client libraries with a unified transport-polymorphic client and single interface tree
- Replace Python template-based generation with `_meta`-driven agent generation: generation consumes `api/<surface>/<module>/spec.md` + `_meta/common` + `_meta/<surface>` standards + exemplar modules to produce headers, implementations, and tests
- Add a thin deterministic spec-coverage verifier (every action/property/event/type in spec frontmatter appears in generated output) plus build and ABI gates; generated code remains committed source
- Regenerate or verify all core modules and unit tests under the new rules
- Python `generate_headers.py` is retired or reduced to the coverage verifier role
- Extension libraries are explicitly out of scope (separate future change); NRDP/Larboard remain as-is

## Capabilities

### New Capabilities

<!-- None: generation behavior revises the existing spec-header-generator capability -->

### Modified Capabilities

- `api-header-client`: Secure client, dual interface trees, and per-path client library requirements are replaced by a unified transport-polymorphic client with a single interface tree
- `spec-header-generator`: Generation mechanism changes from deterministic Python templates to meta-spec-driven agent generation with deterministic verification

## Impact

- `include/firebolt/core/FireboltClient.h`, `src/core/FireboltClient.cpp`: new constructor overload and internal envelope handling
- Deleted: `include/firebolt/secure/`, `src/secure/core/client/` (FireboltSecureClient, EnvelopeWrapper relocated into core client)
- `api-header-client` main spec requirements for secure path are removed/narrowed
- `scripts/generate_headers.py` retired or reduced; new coverage-verification script and generation workflow/skill added
- Depends on `meta-specs` change (`_meta/common`, `_meta/core`) landing first
- Build: `libfirebolt-core` gains protobuf dependency for envelope codec (or codec stays in a linked support lib — decided in design)
