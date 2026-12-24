# Tasks

## 1. Operation state and wrapper fixes

- [x] 1.1 Rework `OperationState`/`IOperationState` so success and error callbacks are registered independently of `FireboltOperation::Then`, and completion dispatch no longer captures the wrapper's raw `this` (weak/shared callback holder per design Decision 3). Verify: a unit test where only `OnError` is registered and the op fails invokes the callback; a test destroying the `FireboltOperation` before the response arrives completes without UAF (run under ASan/TSan if available).
- [x] 1.2 Make `FireboltOperation::Cancel()` remove the operation from `pendingRequests` (back-pointer or cancel hook per design Decision 5). Verify: unit test cancels an op, delivers its response, and asserts the response is discarded and other pending ops are unaffected.
- [x] 1.3 Apply crypto-style post-completion callback semantics: callbacks registered after completion invoke immediately (matching kind) or are discarded. Verify: unit tests for `Then`/`OnError` registered before and after success and error completion.

## 2. Client shutdown, disconnect, and send guards

- [x] 2.1 In `FireboltClient::Impl`, drain `pendingRequests` with error `Complete()` on `OnConnectionStatusChanged(false)` and in `shutdown()`, ordering `isShutdown`/lifetime invalidation before the drain (design Decision 1). Verify: integration test with `MockTextTransport` — start `Send()`, simulate disconnect, assert `Get()` returns an error JSON promptly.
- [x] 2.2 Add `isShutdown` guards to `Send()` and `Subscribe()` under `m_impl->mutex`; post-shutdown calls return immediately-failed operations / invalid subscriptions without transport access. Verify: unit test calls `Send()` after `shutdown()` and asserts error completion and zero transport sends.
- [x] 2.3 Ensure unsubscribe path sends no gateway traffic after shutdown (already partially guarded — extend to subscribe-ACK cleanup paths). Verify: unit test destroys a `FireboltSubscription` after `shutdown()` and asserts no send.

## 3. Callback dispatch threading

- [x] 3.1 Add a process-wide callback dispatcher (leaked singleton, detached thread, `catch (...)` per task) mirroring crypto's `CallbackDispatcher`; route `OperationState` completion callbacks through it. Verify: unit test with a blocking `Then` callback asserts a second operation's callback still fires; a throwing callback does not terminate the process.
- [x] 3.2 Move `EventRegistry::DeliverEvent`/`CancelSubscription`/`CancelAll` user-callback invocation onto the dispatcher (or an equivalent off-transport-thread mechanism), preserving per-listener ordering and the inflight-counter/self-unsubscribe semantics. Verify: existing subscription unit tests pass; new test asserts event delivery works when a listener callback blocks briefly.
- [x] 3.3 Audit `FireboltOperation`/`FireboltSubscription` wrappers for crypto-style `m_impl` copy-before-use on every entry point. Verify: code review + existing tests pass.

## 4. Serialized send path and client lifetime

- [x] 4.1 Introduce a single-sender queue + detached sender thread in `FireboltClient::Impl` (CV + lifetime-token exit, per design Decision 6); route all `SendJsonRpc` traffic through it and complete the owning operation with error JSON on send failure. Verify: unit test fires concurrent `Send()` calls on `MockTextTransport` and asserts every request arrives intact and in FIFO order.
- [x] 4.2 Replace raw `FireboltClient*` capture in transport callbacks with lifetime-safe ownership (extend `ClientLifetimeState`/weak capture per design Decision 7); delete move constructor/assignment on `FireboltClient` after confirming no in-repo callers move it. Verify: unit test moves-then-destroys is impossible at compile time; destruction with registered callbacks does not crash and waits for in-flight callbacks.
- [x] 4.3 Make `SubscriptionState` (`src/common/StateFactory.cpp`) thread-safe: atomic `m_handleId` or mutex-guarded access; idempotent `Unsubscribe()`. Verify: unit test hammers `IsActive()`/`Unsubscribe()`/`FireboltSubscription` destruction from multiple threads under TSan.
- [x] 4.4 Audit transport implementations (`IFireboltTextTransport`/`IFireboltBufferTransport` impls, e.g. websocket transport) for `send()` racing `disconnect()`/callbacks; add internal locking or disconnect guards where missing (design Decision 9). Verify: unit test issues `send()` concurrently with `disconnect()` and asserts no crash and defined failure.

## 5. Integration verification

- [x] 5.0 Add unit tests for re-entrant operations (`Send()`/`Subscribe()` inside `Then`/event callbacks) and for timeout semantics (`Get()` timeout leaves op pending, later response completes it, `IsCompleted()`/`HasError()` stay false). Verify: new tests pass.

- [x] 5.1 Add integration coverage in `tests/integration/` (e.g., extend `test_websocket_lifecycle.cpp` or a new client-lifecycle test) for: disconnect fails pending ops, shutdown fails pending ops, subscription cancel-on-disconnect still delivers `cancelled`, post-shutdown Send fails fast. Verify: `ctest`/build target for integration tests passes.
- [x] 5.2 Run the full unit + integration suites and the ABI check; update `docs/` or header comments where callback threading is documented. Verify: all tests pass and documented callback-threading contract matches implementation.
