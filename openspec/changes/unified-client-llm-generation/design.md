# Design

## Context

See proposal.md for motivation. Key facts established during exploration:

- `IFireboltTextTransport` and `IFireboltBufferTransport` are structurally identical — only `send`/`onMessageReceived` differ (`std::string` vs `std::vector<uint8_t>`)
- `FireboltClient::OnTransportMessage` and `FireboltSecureClient::OnTransportMessage` implement the same JSON-RPC routing (pending-request correlation, subscription ACK/cancel, id-based vs method-based event delivery, stale-event guards) — ~200 lines duplicated
- `EnvelopeWrapper` is a pure 104-line protobuf codec; no heartbeat or auth logic exists client-side (`RpcHeartbeat` is unimplemented; `SecureTransport` owns the UDS/eyil connection)
- Secure path correlates on envelope `request_id`; text path correlates on JSON-RPC `id` — the unified client allocates one id used for both
- `include/firebolt/secure/core/` contains exactly one module (`Lifecycle.h`); consolidation is cheapest now
- `pimpl-binary-compatibility` has Pimpl'd `FireboltClient` and converted all core modules — this change builds on that, not around it
- `meta-specs` change produces `_meta/common` + `_meta/core` — this change's generation work consumes them
- `openspec/specs/api/crypto/spec.md` exists in frontmatter format but is consumed by nothing; crypto client is hand-written from `_meta/crypto`

## Goals / Non-Goals

**Goals:**
- One `FireboltClient` serving text and buffer transports via constructor overloads
- Delete the `firebolt/secure/core/` tree and `FireboltSecureClient`
- Meta-spec-driven generation workflow with deterministic verification
- Single `firebolt/core/` interface tree for all transports

**Non-Goals:**
- Extension libraries (NRDP/Larboard) — separate change; they keep current form
- Crypto client regeneration — crypto already follows `_meta/crypto`; revisit later
- Heartbeat implementation (`RpcHeartbeat`) — transport-level concern, deferred
- Changing wire protocols or the protobuf schema
- Converging crypto/core versioning or error models (open question in meta-specs)

## Decisions

### Decision 1: Constructor overloads inside one client (Option A)
`FireboltClient` gains `FireboltClient(std::shared_ptr<IFireboltBufferTransport>)` alongside the existing text-transport constructor. `Impl` holds a transport variant; `Send`/`Subscribe` build identical JSON-RPC strings; only framing differs — text sends the string, buffer wraps it via `EnvelopeWrapper` and sends bytes. Incoming buffer messages are unwrapped to JSON-RPC strings, then flow through the single existing routing core.

Rationale: matches the agreed direction; envelope `request_id` and JSON-RPC `id` share the client's existing `nextRequestId` allocation, preserving correlation semantics. Alternative considered: a transport adapter presenting `IFireboltTextTransport` over the buffer transport — rejected because it forces JSON parsing inside the adapter to recover the request id, and hides envelope semantics that belong to the client.

### Decision 2: Envelope codec moves into core client Impl
`EnvelopeWrapper` logic relocates from `src/secure/core/client/` into `FireboltClient`'s implementation (private, not in public headers). `libfirebolt-core` gains a protobuf dependency — acceptable because `protobuf_generate_cpp` and `include/firebolt/proto` already exist for the secure path; alternatively the codec compiles into a small support object linked by core. Final placement decided at implementation; spec only requires the behavior.

### Decision 3: Secure surface deletion, not deprecation
`include/firebolt/secure/`, `src/secure/core/client/`, and `FireboltSecureClient` are removed outright. Rationale: pre-release surface with one module; a deprecated parallel API would defeat the consolidation. The `api-header-client` delta removes the three secure-path requirements.

### Decision 4: Generation = agent + meta-specs + exemplars, verified deterministically
The Python generator's role splits in two:
- *Rules* → `_meta/common` + `_meta/core` docs (authored by `meta-specs` change)
- *Exhaustiveness* → a thin deterministic verifier: parse spec frontmatter, assert every declared action/property/event/type appears in generated headers; plus build and ABI gates

The agent (via an OpenSpec skill, e.g., `/generate-module`) reads spec + meta-specs + one exemplar module and writes `.h`/`.cpp`/tests. Output is committed; regeneration is deliberate and reviewed. Rationale: crypto proved agent-driven generation from meta-specs works; the Python generator's cost is encoding every C++ idiom as template logic. Alternative considered: LLM→IR→deterministic renderer — rejected because the renderer would still need to know every idiom (the hard part), while parsing YAML was never the bottleneck.

### Decision 5: Python generator retires after verification parity
`scripts/generate_headers.py` is not deleted until the new pipeline reproduces or supersedes its output for all core modules. It remains the fallback/reference during migration; the coverage verifier may reuse its frontmatter parser.

## Risks / Trade-offs

- [Risk] Agent-generated code drops spec elements → Mitigation: mandatory coverage verifier; generation not accepted until it passes
- [Risk] Nondeterministic output churns diffs → Mitigation: generated code is committed; regeneration is explicit per-module or per-surface, reviewed as normal changes
- [Risk] Unified client grows a mode flag that leaks into module code → Mitigation: spec requires identical `Send`/`Subscribe` behavior; module interfaces never see transport type (single interface tree requirement)
- [Risk] `api-header-client` spec is also being modified by unarchived `pimpl-binary-compatibility` → Mitigation: deltas are requirement-scoped; sync order resolved at archive time; conflicts surfaced then
- [Risk] Protobuf dependency in libfirebolt-core is unwanted for text-only consumers → Mitigation: codec is internal; if dependency proves objectionable, extract to a support lib behind the same Impl seam (design allows either)

## Migration Plan

1. Land `meta-specs` change (`_meta/common`, `_meta/core`)
2. Add buffer-transport constructor + internal envelope handling to `FireboltClient`; port `FireboltSecureClient`'s routing semantics into the shared core (much is already duplicated — unify, don't copy twice)
3. Migrate `firebolt/secure/core/Lifecycle` usage to `firebolt/core/Lifecycle` with buffer-backed `FireboltClient`; delete secure tree
4. Author generation skill + coverage verifier; generate/verify one module (Accessibility) as pilot
5. Regenerate or verify remaining core modules and unit tests; retire or shrink `generate_headers.py`
6. Update CMake targets (`generate-headers`, secure client lib) and docs

Rollback: secure tree deletion is the only irreversible-looking step — keep `FireboltSecureClient` sources in git history; pre-release API means no consumer breakage policy applies, but the old tree can be restored from the parent commit if needed.

## Open Questions

- Should `FireboltClient` expose transport-type introspection (e.g., `TransportKind()`)? Deferrable — add only if a consumer need appears; spec doesn't require it.
- Does secure mode need `schema_version` negotiation per connection? Currently hardcoded (`kJsonRpcSchemaVersion`); revisit if gateway requires negotiation.
