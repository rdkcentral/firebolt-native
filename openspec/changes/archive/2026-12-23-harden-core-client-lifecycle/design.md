# Design

## Context

`FireboltClient` (`src/core/FireboltClient.cpp`) owns `pendingRequests`
(`unordered_map<uint64_t, shared_ptr<IOperationState>>`), `subscriptionMethods`,
and an `EventRegistry`. `OperationState`
(`src/common/src/OperationState.cpp`) provides mutex+CV completion with a single
stored callback. `FireboltOperation` wraps the state and stores user callbacks
on itself. `FireboltSubscription`/`SubscriptionState` delegate to
`EventRegistry`.

The crypto layer (`src/crypto/client/`) already solved the same problems:
`CryptoClientImpl` uses a lifetime token, a single sender thread, a
`CallbackDispatcher`, `failAllPending()`, and `invokeHandler` exception
containment. This change ports those standards to the core path. See
proposal.md for motivation.

## Goals / Non-Goals

**Goals:**
- Every pending request reaches a terminal state on disconnect, shutdown, or
  client destruction — never hangs.
- User callbacks never run on transport threads and never escape into transport
  or dispatcher code.
- `FireboltOperation` handles are safe to destroy early; `OnError` works
  standalone; `Cancel()` removes pending state.
- Concurrent `Send()` calls produce well-formed, ordered transport writes.
- `FireboltClient` move/destruction is memory-safe; subscription state is
  thread-safe.

**Non-Goals:**
- Changing public API signatures or the JSON-RPC wire protocol.
- Crypto-style two-tier request-id correlation or payload-case validation
  (JSON-RPC `id` correlation is already exact for both transports; revisit only
  if a transport that rewrites ids is added).
- Reworking `EventRegistry`'s listener model — it is already hardened; only
  minor adjustments if dispatch moves threads.
- Backpressure/queue limits on the send path.

## Decisions

### 1. Fail pending requests via `OperationState::Complete(errorJson)`

On `OnConnectionStatusChanged(false)` and in `shutdown()`, drain
`pendingRequests` under `m_impl->mutex`, erase entries, and `Complete()` each
with a JSON-RPC error payload (same shape `Send()` already uses for send
failures). This reuses the existing error channel — `HasError()`/`GetError()`
parse `"error"` — so no new API surface is needed.

*Alternative:* add a `Fail()` method to `IOperationState`. Rejected: `Complete`
with an error JSON already expresses failure through the public contract, and
adding interface methods expands the ABI surface for no behavioral gain.

Ordering detail (mirroring crypto's lifetime-token reset): set
`isShutdown = true` and mark lifetime dead *before* draining, so callbacks or
re-entrant `Send()` calls triggered by the error completions fail fast instead
of re-enqueueing.

### 2. Guard `Send()`/`Subscribe()` with `isShutdown` under the same mutex

`Send()` checks `isShutdown` inside the lock that allocates `requestId`, and
returns an immediately-`Complete()`d error operation otherwise. `Subscribe()`
does the same and returns an invalid `FireboltSubscription`. This closes the
"registered but never completed" hole; it also subsumes the existing
`SendUnsubscribeRequest` guard.

### 3. Move `OperationState` callback dispatch into the state, decoupled from the wrapper

Root cause of the `OnError`-only and UAF bugs: `FireboltOperation::Then`
registers the dispatcher lambda (capturing `this`) on the state, and `OnError`
only stores a member. Fix by making `OperationState` itself own both callbacks:

- `IOperationState::OnComplete` stays for compatibility, but `OperationState`
  gains internal `OnSuccess`/`OnError` registration (or `FireboltOperation`
  registers one dispatcher that reads callbacks through a `weak_ptr`-like
  indirection).
- The stored dispatcher captures a `std::weak_ptr` to a small shared callback
  holder owned jointly by the wrapper and the state, so a destroyed
  `FireboltOperation` simply finds expired callbacks instead of dereferencing
  `this`.
- Registration after `m_completed` invokes the matching callback immediately
  (success→success, error→error) and discards the other — same rule crypto's
  `TypedOperationImpl` uses.

*Alternative:* keep capturing `this` but have `FireboltOperation`'s destructor
unregister. Rejected: racy — the state may complete concurrently with
destruction, and unregistering under the state mutex still leaves a window.
Weak ownership is the crypto-proven pattern.

### 4. Dispatch user callbacks on a dedicated thread

Add a process-wide callback dispatcher equivalent to crypto's
`CallbackDispatcher` (leaked singleton, detached thread, `catch (...)` per
task). `OperationState::Complete` posts the user callback invocation instead of
calling it inline; `EventRegistry::DeliverEvent`/`Cancel*` likewise post (or
the registry keeps its own dispatch — see Risks). This removes the
"blocking callback stalls transport thread" hazard and gives one place for
exception containment.

Threading contract note: callbacks may already run on arbitrary threads today
(transport thread); moving them to a dispatcher thread is not an API break.

### 5. `Cancel()` erases from `pendingRequests`

`IOperationState::Cancel()` is invoked through the wrapper, which lacks client
access. Add an `OnCancel` hook (or have `FireboltClient` expose an internal
`RemovePending(requestId)` the wrapper calls via a back-pointer established at
`Send()` time). On cancel: mark complete, erase map entry under mutex; a late
response then finds no entry and is discarded — matching crypto's "stale
response" drop.

*Alternative:* leave the map entry and rely on `m_cancelled` in `Complete()`.
Rejected: the entry leaks until a response arrives (which may be never), and
the state stays visible to `GetResponse()` consumers.

### 6. Serialize sends through a sender queue

Introduce a single-sender queue in `Impl` mirroring `CryptoClientImpl`:
`SendJsonRpc` enqueues `{bytes}` and notifies a CV; a detached sender thread
pops and calls `transport->send()`. The sender holds a `shared_ptr` to Impl
state (or Impl is itself `shared_ptr`-held) and exits when the lifetime token
expires — same `weak_ptr<int>` lifetime pattern as crypto, which also fixes
the move problem (see Decision 7) more cheaply than refcounting callbacks.

Send failure completes the affected operation with error JSON. Because ids
(not ordering) drive correlation, FIFO ordering is a transport-integrity
guarantee, not a correctness requirement — but it prevents interleaved writes
on transports that don't internally lock.

*Alternative:* keep synchronous `send()` on the caller thread and document
"don't call Send concurrently". Rejected: the review standard set by crypto is
that the client tolerates concurrent use.

### 7. Fix move semantics via shared Impl ownership

`FireboltClient` currently holds `unique_ptr<Impl>` while transport callbacks
capture raw `this`. Two-part fix:

- Callbacks capture `weak_ptr`/`shared_ptr` to a lifetime object owned by Impl
  (the existing `ClientLifetimeState` already plays this role — extend it so
  the callback target is `weak_ptr<Impl>`-equivalent rather than `FireboltClient*`).
- Delete the move constructor/assignment (`= delete`) OR implement move by
  transferring Impl *and* keeping callbacks valid. Deleting is simpler and
  matches crypto (`CryptoClient` is non-copyable/non-movable in practice via
  Pimpl). **Decision: delete move operations** — a movable client whose
  callbacks dangle is worse than a compile error. Flag as a minor API change;
  no in-repo caller moves clients (verify during implementation).

`shutdown()` already waits on `inflightCallbacks`; keep that, and add the
pending-request drain from Decision 1.

### 8. Subscription state thread safety

`SubscriptionState::m_handleId` is accessed without synchronization. Guard it
with a mutex (or make `Unsubscribe`/`IsActive`/`GetHandleId` atomic via
`std::atomic<uint64_t>` — handle IDs are only ever read/written as whole
values, so atomic is sufficient and cheaper). `Unsubscribe` becomes idempotent
naturally: second call sees `m_handleId == 0` and returns false. The
unsubscribe callback already no-ops after shutdown via the `isShutdown` guard;
keep it.

### 9. Transport concurrency contract

The sender thread calls `transport->send()` while `disconnect()` and inbound
callbacks may run concurrently. Audit `IFireboltTextTransport`/
`IFireboltBufferTransport` implementations (websocket transport) for races
between `send()` and `disconnect()`/callbacks; fix any that assume mutual
exclusion (e.g., guard internal state with a mutex, make `send()` return false
once disconnected). The new `transport-interface` spec requirement records
this contract for all transports.

### 10. Timeout semantics are already correct — assert, don't change

`OperationState::Get()` uses `wait_for` on `m_completed` and never marks the
operation complete on timeout, so a timed-out op stays pending, `IsCompleted()`
is false, and `HasError()` is false — already matching the new spec
requirement and `_meta/common`'s "returns or reports an error on failure or
timeout". No API change needed; add regression tests only.

### 11. Meta-standard promotion

The `_meta/common` delta records the hardened lifecycle pattern as a shared
standard so future surfaces (media, extension clients) adopt it. Implementation
work is limited to this change; the spec text is the deliverable.

## Risks / Trade-offs

- [Callbacks moving to a dispatcher thread changes which thread user code
  observes] → Document in header comments; crypto already established this
  contract. Ordering per operation is preserved by single-thread dispatch.
- [Deleting move ops is technically an API break] → Verify no callers rely on
  it; `FireboltClient` is typically held by `shared_ptr`/stack in apps. If a
  caller needs move, revisit.
- [Sender thread adds a detached thread per client] → Same trade-off crypto
  accepted; exits on lifetime expiry. Long-lived clients pay one thread.
- [Draining pendingRequests with error JSON makes `GetError()` return
  "Failed to send request"-style strings] → Reuse existing error JSON shapes;
  distinguish disconnect ("connection lost") from send failure for debuggability.
- [EventRegistry callbacks on dispatcher thread + inflight counters] →
  `RemoveListener`'s wait-for-inflight loop still works (counters decrement on
  dispatcher thread); verify no deadlock where a callback unsubscribes itself —
  crypto solved the analogous case with swap-under-lock; mirror that.

## Migration Plan

No data or wire migration. Behavior changes: callbacks may run on a different
thread; operations that previously hung now complete with errors — strictly an
improvement. Rollback is a code revert; no persisted state involved.

## Open Questions

- Whether `FireboltSubscription`/`FireboltOperation` wrappers need the same
  `m_impl` copy-before-use hardening crypto applies — likely yes for symmetry;
  confirm during implementation.
