# Proposal

## Why

`CryptoClient`/`CryptoOperation` went through several code-review hardening
rounds (lifetime tokens, pending-op drain on disconnect, dedicated sender and
callback threads, exception containment, response correlation checks). The core
`FireboltClient` / `FireboltOperation` / `FireboltSubscription` path predates
those reviews and lacks equivalent guarantees: pending requests hang forever on
disconnect or shutdown, `OnError`-only operations never fire, the operation
callback lambda can use-after-free, a moved-from client crashes in its
destructor, and user callbacks run inline on the transport thread where a
blocking callback stalls all response processing.

## What Changes

- On transport disconnect and on `shutdown()`, all pending requests are
  completed with an error response instead of remaining queued forever.
- `Send()` after `shutdown()` returns an immediately-failed operation and never
  touches the transport; no new pending entries are created post-shutdown.
- `FireboltOperation::OnError` works standalone (without a prior `Then()`), and
  the completion dispatcher no longer captures the wrapper's raw `this`, so a
  destroyed `FireboltOperation` cannot be dereferenced by a late response.
- `FireboltOperation::Cancel()` removes the operation from the client's
  pending-request map so a late response cannot complete it.
- User success/error callbacks are dispatched off the transport receive thread
  (dedicated dispatcher) and are fully exception-contained (`catch (...)`),
  matching the crypto `CallbackDispatcher` standard.
- `FireboltClient` move semantics are made safe: the moved-from object no
  longer crashes in `~FireboltClient()`, and transport callbacks cannot
  reference a moved-from `this`.
- Transport `send()` calls are serialized through a single sender path so
  concurrent `Send()` calls cannot interleave on the transport and blocking
  sends do not stall unrelated callers.
- Subscription state (`ISubscriptionState`) becomes safe for concurrent
  `Unsubscribe()`/`IsActive()` calls.

## Capabilities

### New Capabilities

- `client-request-lifecycle`: Lifecycle, threading, and completion guarantees
  for `FireboltClient` requests and `FireboltOperation` handles — pending-op
  failure on disconnect/shutdown, post-shutdown send rejection, callback
  dispatch threading and exception containment, cancellation semantics, and
  client move/lifetime safety.

### Modified Capabilities

- `event-subscription`: Subscription state becomes safe under concurrent
  unsubscribe/active queries, and no gateway subscribe/unsubscribe traffic is
  emitted once the client is shut down.
- `transport-interface`: Transports must tolerate `send()` racing with
  `disconnect()` and inbound callbacks, since the client serializes sends but
  not send-vs-disconnect.
- `_meta/common`: Promote the client lifecycle hardening pattern (lifetime
  token, fail-all-pending, off-transport-thread callback dispatch, exception
  containment, serialized sends) as a shared standard for all surfaces.

## Impact

- `src/core/FireboltClient.cpp`, `include/firebolt/core/FireboltClient.h`:
  pending-request drain, shutdown guards, sender serialization, move safety.
- `src/common/FireboltOperation.cpp`, `include/firebolt/common/FireboltOperation.h`,
  `src/common/src/OperationState.cpp`, `src/common/include/firebolt/common/OperationState.h`:
  callback registration/dispatch fixes, cancel semantics.
- `src/common/StateFactory.cpp`, `src/common/FireboltSubscription.cpp`:
  subscription-state thread safety.
- `src/common/src/EventRegistry.cpp`: minor adjustments if callback dispatch
  moves off the transport thread.
- `src/common/src/OperationState.cpp`, `include/firebolt/common/IOperationState.h`:
  blocking-wait timeout semantics verification (no API change expected).
- No public API signature changes; behavior changes are limited to error
  delivery timing and threading context of callbacks (callbacks may now run on
  a dispatcher thread rather than the transport thread — already not guaranteed
  by the API).
- Tests under `src/core/tests` and `src/common/tests` need new coverage for
  disconnect/shutdown/move/concurrency scenarios.
