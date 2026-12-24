# TODO

## Pimpl move-assignment sweep

- [x] Audit complete: every `unique_ptr<Impl>` class with an inline `operator=(T&&) noexcept = default` was fixed — move-assign is now declared in the header and `= default`ed in the `.cpp` (15 classes: Accessibility ×2, Actions, Device ×2, Discovery ×2, Lifecycle2, SpeechSynthesis, VideoOutput ×3, NRDP ×3). All remaining inline move-assigns are `shared_ptr<Impl>` operation wrappers — exempt (type-erased deleter). Module classes without declared move ops (Audio, Display, Network, Metrics, Window, etc.) are non-movable by design (user-declared dtor suppresses implicit moves; they are `GetXHandle` singletons).
- [x] Adjacent same-class bug found via new coverage: `~Device()`, `~Accessibility()`, `~Advertising()` were inline `= default` — consumers constructing these directly couldn't even destroy them (incomplete `Impl`). All three dtors are now declared in headers and `= default`ed in `.cpp`s. Verified no other inline dtor bodies/`= default` remain on `unique_ptr<Impl>` classes.
- [x] Consumer-side move-assignment coverage added per family: `UnitDevice.Device_MoveAssignment`, `UnitDevice.HdrCapabilitiesSubscription_MoveAssignment`, `UnitDiscovery.Discovery_MoveAssignment`, `UnitDiscovery.DiscoveryV2_MoveAssignment` (DiscoveryV2 also exercises base+member composed move-assign).
- [x] `_meta/common/CHECKLIST.md` Pimpl section now states the rule: dtors and move-assign over `unique_ptr<Impl>` must be defined where `Impl` is complete; `shared_ptr<Impl>` exempt.

### Already fixed

`FireboltOperation` and `FireboltSubscription` converted from `shared_ptr<I*State>` members to true Pimpl (`unique_ptr<Impl>`, Impl defined in the .cpp holding the state + callback box). Move ctor/assign are declared in the headers and defaulted in the .cpp — the GCC/libstdc++ incomplete-`Impl` rule this sweep is about. All typed wrappers compose these by value (no inheritance), so the public API is unchanged; `IsValid`/`IsCompleted`/`Get(timeout)` moved out-of-line. Verified on both build trees (23/23 websocket, 31/31 Eyil).

The four common primitive subscription wrappers were fixed for the current PR comment:

- `BoolSubscription`
- `StringSubscription`
- `UInt64Subscription`
- `StringArraySubscription`

Coverage was added in `tests/unit/test_unit_operations.cpp` via `ExpectMoveAssignment`.

### Verified example of the broader issue

`firebolt::core::device::HdrCapabilitiesSubscription` still has inline move assignment with `std::unique_ptr<Impl>` and fails the same GCC 13 compile check inside Docker when a consumer move-assigns it.

### Candidate files/types to audit

These are candidates found by inspection, not yet fixed:

- `include/firebolt/core/Actions.h`
  - `IntentPayloadSubscription`
- `include/firebolt/core/Accessibility.h`
  - `ClosedCaptionsSettingsSubscription`
  - `VoiceGuidanceSettingsSubscription`
- `include/firebolt/core/Device.h`
  - `Device`
  - `HdrCapabilitiesSubscription`
- `include/firebolt/core/Discovery.h`
  - `Discovery`
  - `DiscoveryV2`
- `include/firebolt/core/Lifecycle2.h`
  - `StateChangedEventSubscription`
- `include/firebolt/core/SpeechSynthesis.h`
  - `UtteranceEventPayloadSubscription`
- `include/firebolt/core/VideoOutput.h`
  - `VideoResolutionSubscription`
  - `HdrCapabilitiesSubscription`
  - `HdcpTypeSubscription`
- `include/firebolt/extension/nrdp/NRDP.h`
  - `InterfaceStatusChangedPayloadSubscription`
  - `InterfaceConfigChangedPayloadSubscription`
  - `InterfaceDetailsChangedPayloadSubscription`
- Internal/non-installed header to audit if the sweep includes non-public Pimpl classes:
  - `src/common/include/firebolt/common/EventRegistry.h` (`EventRegistry`)

Note: operation wrappers using `std::shared_ptr<Impl>` are not affected by this specific incomplete-delete issue.

## Overload-resolution audit

- [x] `FireboltObject::set` had no `const char*` overload, so `set("k", "literal")` silently bound to the `bool` overload (pointer→bool beats user-defined `const char*`→`std::string`) and serialized `true`. Fixed by adding `set(const std::string&, const char*)` forwarding to the string setter, plus `UnitActions.Start_SerializesStringLiteralAsString` coverage. **Audit complete:** enumerated every multi-signature overload set across `include/` — the only true type-varied set is `FireboltObject::set` (all others are interface/impl pairs or identical signatures). `Send`/`Subscribe`/transport APIs have single signatures. No other literal→bool traps found.
- [x] `FireboltOperation` classified errors via `response.find("\"error\"")`, which matched `"error"` inside result strings/nested members and suppressed success callbacks. Fixed with `detail::HasJsonRpcError` (parsed top-level member check) used by `DispatchCompletion`, `HasError()`, `GetError()`, and a parse-based `ExtractErrorMessage`. Covered by `Lifecycle.ResultStringContainingError_FiresSuccessCallback` and `Lifecycle.ResultWithNestedErrorMember_IsNotTreatedAsError`. Verified no other substring JSON scans remain in `src/`.
- [x] `FireboltOperation` callback box retained fired callbacks forever; typed `Then()` lambdas capture `shared_ptr<Impl>` which owns the operation, forming `Impl → op → box → lambda → Impl` cycles that leaked completed operations. Fixed by releasing stored callbacks on every terminal path: `DispatchCompletion` (success+error), `InvokeIfCompleted` empty-response (cancelled), and `Cancel()` (moved out-of-line). Covered by `UnitOperations.ThenCallbackCycleBrokenAfter{Completion,Error}` and `UnitOperations.CallbackCycleBrokenAfterCancel` (weak_ptr expiry). Note: `FireboltSubscription` callbacks are long-lived by design and were not audited for analogous retention.
- [x] `SubscriptionState` destructor was a no-op, so move-assigning/resetting a `FireboltSubscription` dropped the last state owner without removing the `EventRegistry` listener — stale callbacks kept firing. Fixed per suggestion: `~SubscriptionState() { Unsubscribe(); }` (idempotent, safe from any thread incl. inside event callbacks via existing self-unsubscribe depth tracking; unsubscribe callback is weak_ptr-guarded). Covered by `UnitSubscriptions.MoveAssignmentUnsubscribesReplacedState`.
- [x] `EventRegistry` had inline `= default` move ops over `unique_ptr<Impl>`: moved-from destruction crashed (`~EventRegistry → CancelAll → null m_impl`), move-assign needed complete `Impl` in caller code, and it silently dropped destination registrations. Fixed with out-of-line move ops (move-assign calls `CancelAll()` first, self-assign guarded), a null-`m_impl` guard in `CancelAll`, and missing `<atomic>`/`<vector>` includes in the header. Covered by new `tests/unit/test_unit_eventregistry.cpp` (internal include dir added to the unit-test target).

## Send-failure handling

- [x] `Subscribe()` queued gateway subscribe jobs with an empty operation-state weak_ptr, so `SenderLoop`'s send-failure path (pending-map erase + `state->Complete`) did nothing for them — `subscriptionMethods` kept the mapping and the EventRegistry listener stayed active forever, and later listeners never retried the gateway call. Fixed: `SendJob` gained an optional `onSendFailure` callback (invoked by `SenderLoop` on send failure/throw), `EnqueueSend` accepts it, and `Subscribe` passes a handler that erases `subscriptionMethods[gatewayRequestId]` and calls `eventRegistry->CancelSubscription(event)` — notifies listeners with `cancelled=true` and restores first-listener retry semantics. Covered by `UnitAudio.Subscribe_SendFailureCancelsSubscriptionAndAllowsRetry` (new `MockTextTransport::SetSendOk` failure injection).
- [x] Related gap, same class: `SendUnsubscribeRequest` enqueued with an empty state and no failure handler — a failed unsubscribe leaves a stale gateway-side subscription. Resolved per decision "log + leave stale": `SendUnsubscribeRequest` now passes an `onSendFailure` that logs via `common::Logging::error` (fires on both enqueue rejection and transport send failure); no retry, subscription stays until disconnect.
- [x] `OnConnectionStatusChanged(false)` already clears `subscriptionMethods` under lock (`FireboltClient.cpp` ~line 645) and ACK routing is guarded by `id == currentRequestId` — audit confirmed no stale-mapping path.

## Queued-send invalidation on disconnect

- [x] `SendQueue`/`SendJob` now carry a connection `generation` (atomic, bumped in `OnConnectionStatusChanged(false)` and `Shutdown`). Jobs are stamped at `EnqueueSend`; `SenderLoop` skips stale jobs after dequeue, and the send lambda re-checks the generation immediately before `transport->send` (returning "sent" so no failure/rollback runs — a stale subscribe job must not cancel a subscription re-established after reconnect). Covered by `UnitAudio.DisconnectInvalidatesQueuedSends`.
- [x] Accepted limitation: a disconnect landing *during* `transport->send()` cannot unsend the in-flight message — the generation check covers jobs not yet inside the transport call. Transport-level fencing (e.g. gateway request IDs / epoch tags) would be needed to close this fully; deferred as out of scope for the client library.
- [x] Transport disconnect-notification audit: `SecureTransport::disconnect()` and `ExampleTransport::disconnect()` fire `callback(false, ...)` synchronously; `WebSocketTransport::disconnect()` did NOT (relied on a racy async close handler during `io_thread.join()`). Fixed: callbacks are detached before cleanup (no double-notification) and the status callback fires synchronously when the transport was connected. Note: `Impl::Disconnect()` is only invoked from `Shutdown()`, which already bumps generation/fails pending itself — this closes the gap for direct transport users and future public Disconnect APIs.

## Removed v1 Lifecycle module

- [x] `firebolt::core::lifecycle` (Lifecycle.h/Lifecycle.cpp, `lifecycle.state`/`lifecycle.onStateChanged` methods, `LifecycleStateOperation`, `LifecycleInterface`) deleted — spec only defines `lifecycle2`. Removed dedicated tests (`test_core_lifecycle`, `test_unified_lifecycle`), stripped module usage from `test_websocket_lifecycle`/`test_unified_client`/`mock_websocket_server.cpp`, updated `include/firebolt/core/README.md` example to Lifecycle2, and pruned README test lists. This also mooted the reported `LifecycleStateOperation::Get` parse-on-error bug (no error channel on that wrapper).
- [x] Renamed for clarity: `test_unit_lifecycle.cpp` → `test_unit_clientlifecycle.cpp`, gtest suite `Lifecycle` → `ClientLifecycle` (17 tests). Also updated `generate-module` SKILL.md exemplars (both copies) from deleted `Lifecycle.h/.cpp` to `Lifecycle2.h/.cpp`, and spec examples referencing `Lifecycle.h`/`Lifecycle.cpp` → `Lifecycle2`.

## Spec corrections

- [x] `metrics.appInfo` spec declared param `build` as an object wrapper (`{"build":{"build":"id"}}`), but the gateway contract is the flat `{"build":"id"}` the code already sends. Fixed `openspec/specs/api/core/metrics/spec.md` (param → `type: string`) and regenerated `docs/api/` (gitignored, generated via `npm run docs:convert`). Added `UnitMetrics.Appinfo_SendsFlatBuildParam` locking the wire shape. `AppInfoParams` (the unused object wrapper struct) remains in `Metrics.h` as generated surface — no method consumes it.

## Interface pointer adjustment

- [x] `GetDiscoveryV2Handle` factory returned `shared_ptr<DiscoveryV2>` → `shared_ptr<void>`, storing the complete-object address; `DiscoveryV2` inherits `IDiscoveryV2` **virtually** so the subobject sits at a nonzero offset (measured 0x18 on GCC/Itanium) and `static_cast<IDiscoveryV2*>(void*)` cannot adjust → wrong `this`/vtable, UB that happened to work on this ABI. Fixed per suggestion: convert to `shared_ptr<IDiscoveryV2>` before erasure so the shared_ptr conversion performs the virtual-base adjustment. `DiscoveryV2` is the only virtual-inheritance interface in the tree (verified by grep). Covered by `UnitDiscovery.DiscoveryV2_InterfacePointerIsAdjusted` (dynamic_cast round-trip address check — fails deterministically on the old code). Note: `GetInterface`'s `shared_ptr<void>` erasure pattern is inherently unsafe for any future virtual-inheritance interface; consider documenting that factories must return the *interface* type, not the concrete type.

## Value-initialization of parsed results

- [x] Module operation `parseX` functions declared `T result;` (default-init), leaving scalar/enum/bool members indeterminate when `read()` skips absent fields — i.e., on error/timeout/empty responses. Value-initialized (`T result{};`) at all sites: `Advertising.cpp` (AdvertisingId), `Network.cpp` (WiFiSignalQuality), `Stats.cpp` (MemoryUsage), `Lifecycle.cpp` ×2 (LifecycleState), `Device.cpp` ×3 + `VideoOutput.cpp` ×3 (HdrCapabilities/VideoResolution), `Display.cpp` ×2 (PhysicalSize/Resolution), `SpeechSynthesis.cpp` ×3 (Voice/UtteranceEventPayload), `nrdp/NRDP.cpp` ×10 (Interface/results/payloads). `UnitAdvertising.AdvertisingId_ErrorResponse` now asserts `ifa_type`/`lmt` are defined. Already-clean sites verified: TextToSpeech, Actions, Accessibility (`T value{}`), Lifecycle2, VideoResolutionOperation, crypto Adapter (proto path, all fields assigned). Module-specific operations still parse error responses into default values rather than surfacing failure — the common typed ops got the `OperationError` contract; whether module ops should follow is a separate spec question.

## Subscription OnEvent dispatch

- [x] `OnEvent()` on all subscription wrappers stored `eventCallback` that nothing ever invoked — listeners registered through the returned subscription got neither events nor cancellation. Fixed by introducing `detail::SubscriptionEventSink` (`src/common/include/firebolt/common/detail/SubscriptionEventSink.h`): `FireboltClient::Subscribe` creates one sink per registration, adds the positional listener as the first handler, and registers a forwarding lambda with `EventRegistry`; the sink is shared with `SubscriptionState` (new `ISubscriptionState::AddEventHandler` virtual, default no-op; `FireboltSubscription::AddEventHandler` public passthrough). Every wrapper's `OnEvent` now compiles its typed callback + parser into a raw handler via `AddEventHandler` — handlers accumulate (positional listener + each OnEvent registration all fire), empty message maps to `cancelled=true` with type-appropriate default payload. Covered by `UnitAudio.OnMuteChanged_OnEventReceivesEventsAndCancellation` and `UnitLifecycle2.OnStateChanged_OnEventReceivesParsedPayloadAndCancellation` (event delivery via `EmitEvent`, cancellation via `setConnected(false)` → `CancelAll`). Note: `larboard` extension has no OnEvent wrappers; nrdp's three were updated and compile-verified on the Eyil-enabled build (31/31 ctest pass).

## Typed operation failure contract

- [x] Typed `Get()` passed empty/error JSON straight into nlohmann parsing, leaking `nlohmann` exceptions across the public API on timeout/error/malformed responses. Fixed per crypto-pattern decision: all six typed ops (`Bool`, `String`, `Int`, `UInt64`, `Double`, `StringArray`) now expose `HasError()`/`GetError()` delegating to the wrapped `FireboltOperation`, and `Get()` routes through `detail::GetSyncResult<T>` (`src/common/include/firebolt/common/detail/Payload.h`) which throws `OperationError` (new type in `FireboltOperation.h`) on timeout/cancel, top-level JSON-RPC error, or unparseable payload — never nlohmann exceptions. Covered by `UnitOperations.IntOperation_Get{Timeout,ErrorResponse,MalformedPayload}ThrowsOperationError` and `IntOperation_HasErrorAndGetError`. Spec gap noted: `_meta/common` "Operation Result Pattern" says errors use "a dedicated error channel rather than exceptions across the boundary" — the sync `Get()` contract now defines that channel as `HasError`/`GetError` + `OperationError`; consider updating the spec.
- [x] `EventRegistry` cancellation barrier raced with the dispatcher queue: `DeliverCallback` incremented `inflight` only when the posted task started executing, so `CancelSubscription()`/`CancelAll()` could return while `cancelled=true` callbacks were still queued — and those bypass the `active` check, so they could run user code after teardown. Worse, the per-delivery `inflight` wait self-deadlocked when `CancelAll()` ran on the dispatcher thread (the outer delivery's own count never reached 0). Fixed with a per-call `pendingWork` counter incremented before `postOrRun` and decremented at task end; cancel paths wait on it instead of `inflight`. `postOrRun` runs inline on the dispatcher thread so the barrier stays deadlock-free there. Covered by `UnitEventRegistry.Cancel{Subscription,All}WaitsForQueuedCancellationCallbacks` (dispatcher occupied by a blocking callback via a second registry) and `CancelAllFromDispatcherThreadDoesNotDeadlock`.
- [x] Typed `Then()` callbacks parsed the raw JSON payload directly (`parseX` → `ExtractPayloadNode().get<T>()`), so a malformed *result* payload threw nlohmann inside the dispatcher thread and the user's callback died silently. Resolved per decision "route to OnError": all 25 typed `Then()` wrappers (6 common ops + core modules + NRDP) wrap parse+deliver in try/catch — on `std::exception` the success callback is skipped and `FireboltOperation::ReportLocalError()` dispatches a synthetic JSON-RPC error through the registered `OnError` channel. Supporting changes in `FireboltOperation.cpp`: `DispatchCompletion` keeps `box->error` armed after a real success dispatch (released on error/empty responses as before, preserving the cycle-breaking invariant), `Impl::localError` lets late-registered callbacks observe the same failure via `InvokeIfCompleted`, and `MakeLocalErrorJson` builds the envelope. Covered by `UnitOperations.TypedThen_MalformedPayloadRoutesToOnError`. Note: crypto operations (`TypedOperationImpl`) parse protobuf fields, not JSON — no equivalent throw path.

## firebolt-common folded into libfirebolt-core

`firebolt-common` remains a STATIC build-time helper, but `src/core` now links it with `--whole-archive` so every public common object ships inside `libfirebolt-core.so`. All test targets link only `firebolt-core` (+ `nlohmann_json` where test sources include it).

Follow-ups:

- [x] Update OpenSpec specs that still describe `libfirebolt-common.so` as a deployed library: `openspec/specs/api-header-client/spec.md` (~lines 78, 192, 239), `openspec/specs/binary-compatibility/spec.md` (~line 99), `openspec/specs/_meta/core/spec.md` (~line 27), `openspec/specs/_meta/core/README.md` (~line 39), and `openspec/specs/extension-build/spec.md` (~line 52, which also mandates extensions PUBLIC-link `firebolt-common`). Specs should say common types ship inside `libfirebolt-core`.
- [x] `src/extension/{nrdp,larboard}/CMakeLists.txt` no longer link `firebolt-common` — both PUBLIC-link only `firebolt-core` and resolve common symbols from `libfirebolt-core.so` at runtime. NRDP additionally PRIVATE-links `nlohmann_json` and `${CMAKE_SOURCE_DIR}/src/common/include` because `NRDP.cpp` uses the internal `firebolt/common/detail/Payload.h` helper; the extension unit-test targets gained explicit `nlohmann_json` links (previously transitive via `firebolt-common`). Verified on the Eyil-enabled build: `libfirebolt-larboard.so` embeds zero common objects; `libfirebolt-nrdp.so` embeds only the `inline` `common::detail::ExtractPayload` weak/COMDAT symbol (harmless — merged by the dynamic linker). 31/31 ctest pass. Note: specs describing `libfirebolt-common.so` as deployed (see item below) should still be updated for consistency.
- [x] Update `README.md` (~lines 134-139) and `docs/index.md` (~line 28) if they imply consumers link/deploy `libfirebolt-common`.
- [x] Eyil-gated targets verified on the Eyil-enabled build: `test_unified_client` (buffer-transport codec tests incl. the mutex-guarded `sent`/`SentCount` synchronization), `test_crypto_integration`, and all integration suites pass — 31/31 ctest. (`test_core_lifecycle`/`test_unified_lifecycle` were deleted with the v1 lifecycle module.)
