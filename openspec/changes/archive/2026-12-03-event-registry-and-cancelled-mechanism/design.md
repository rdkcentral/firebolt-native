# Design

## Context

The current subscription implementation uses ISubscriptionState, where each Subscribe<T>() call creates a new subscription state and sends a separate request to the gateway. This does not comply with Firebolt's wire protocol (missing `listen` parameter) and lacks optimization for multiple listeners subscribing to the same event. Additionally, there is no mechanism to notify applications when subscriptions are cancelled due to WebSocket disconnections or subscription failures.

The transport interface already provides `onConnectionStatusChanged` callback for connection state changes, but FireboltClient does not currently use it. Generated headers use event callback signatures without a cancelled parameter.

## Goals / Non-Goals

**Goals:**
- Comply with Firebolt wire protocol for subscribe/unsubscribe requests
- Optimize gateway calls by sharing subscriptions across multiple listeners
- Provide cancelled notification to applications for connection failures
- Maintain per-client isolation of subscription state
- Replace ISubscriptionState with a centralized EventRegistry

**Non-Goals:**
- Cross-client subscription sharing (reference counting is per-client only)
- Automatic reconnection and resubscription logic
- Subscription persistence across client restarts
- Changes to the transport layer interface

## Decisions

### EventRegistry as centralized subscription manager

**Decision:** Use a single EventRegistry per FireboltClient to manage all shared subscriptions, instead of per-subscription ISubscriptionState objects.

**Rationale:** EventRegistry can track listener counts and gateway subscription state per event, enabling multi-listener optimization. It provides a single place to handle connection status changes and deliver cancelled notifications to all affected listeners.

**Alternatives considered:**
- Keep ISubscriptionState and add reference counting: Would require coordination between multiple state objects, increasing complexity.
- Use a global registry across all clients: Would break per-client isolation and require thread-safety across client boundaries.

### Callback type erasure with string payloads

**Decision:** Store callbacks as `std::function<void(const std::string&)>` in EventRegistry, with parsing happening in each listener's lambda via ParseJsonRpcEvent<T>.

**Rationale:** This matches the current pattern where parsing happens in the Subscribe() lambda. Type erasure allows EventRegistry to be generic across all event types without template explosion.

**Alternatives considered:**
- Store typed callbacks: Would require EventRegistry to be templated or use variant types, significantly increasing complexity.
- Parse once and deliver typed values: Would require EventRegistry to know the event type at registration time, complicating the generic interface.

### Handle IDs for listener identification

**Decision:** Each listener gets a unique handleId for removal, while each event has a gatewayRequestId for the subscribe/unsubscribe call.

**Rationale:** Separates listener-level identity from gateway-level identity. Multiple listeners share one gateway subscription, so they need separate identifiers for individual removal.

**Alternatives considered:**
- Use subscription ID for both: Would conflate listener removal with gateway unsubscription, breaking the multi-listener optimization.
- Use callback pointer as ID: Unsafe if callbacks are moved or copied; handle IDs are stable and explicit.

### Cancelled as boolean parameter in callback signature

**Decision:** Change event callback signature from `std::function<void(const T&)>` to `std::function<void(const T&, bool cancelled)>`.

**Rationale:** Explicit parameter makes cancellation visible in the callback signature. Applications can check the flag before processing event data. Matches the Firebolt Web API pattern.

**Alternatives considered:**
- Separate callback for cancellation: Would require registering two callbacks per subscription, increasing API surface.
- Exception-based cancellation: Would require try/catch in every listener, which is more cumbersome than a boolean flag.

### Connection status callback for cancellation

**Decision:** Register FireboltClient as a listener on the transport's `onConnectionStatusChanged` callback to trigger cancellation on disconnect.

**Rationale:** The transport already provides this notification. Using it ensures immediate notification of connection loss without polling.

**Alternatives considered:**
- Detect disconnect via failed send: Would be reactive rather than proactive, potentially missing cancellations if no sends are attempted.
- Periodic health checks: Adds unnecessary complexity when the transport already provides status callbacks.

### Remove ISubscriptionState entirely

**Decision:** Remove ISubscriptionState.h and SubscriptionState.cpp, replacing their functionality with EventRegistry.

**Rationale:** EventRegistry provides all the functionality of ISubscriptionState (subscription tracking, unsubscription, callback delivery) in a more centralized way. Keeping both would create confusion and maintenance burden.

**Alternatives considered:**
- Keep ISubscriptionState for gateway-level state: Would add an unnecessary abstraction layer; EventRegistry can manage gateway state directly.
- Repurpose ISubscriptionState as interface for EventRegistry: Would require rewriting the interface anyway; better to start fresh with EventRegistry.

## Risks / Trade-offs

### Thread safety complexity

**Risk:** EventRegistry must be thread-safe since callbacks may be invoked from transport threads while listeners are added/removed from application threads.

**Mitigation:** Use mutex locks around all EventRegistry operations. Use condition variables for safe unsubscription that waits for in-flight deliveries (pattern already established in current SubscriptionState).

### Error handling on subscribe failure

**Risk:** If a subscribe request fails after listeners have been added locally, those listeners need to be cleaned up and notified of cancellation.

**Mitigation:** On error response from gateway, call EventRegistry::CancelSubscription(event) to deliver cancelled=true to all listeners and remove the event from registry. Do not keep partially-subscribed listeners.

### Backward compatibility for generated headers

**Risk:** Changing callback signature from `std::function<void(const T&)>` to `std::function<void(const T&, bool cancelled)>` breaks existing application code.

**Mitigation:** This is a pre-release change with no active users. Regenerate all generated headers from specs to include the new signature. Document the breaking change in release notes.

### Migration from ISubscriptionState to EventRegistry

**Risk:** Removing ISubscriptionState requires updating all code that depends on it, including FireboltSubscription and generated headers.

**Mitigation:** This is a coordinated change. Update FireboltSubscription to use handleId-based approach instead of ISubscriptionState. Regenerate all module headers. Update integration tests to handle new signature and behavior.

## Migration Plan

1. Implement EventRegistry.h with SharedSubscription and CallbackHandle structures
2. Implement EventRegistry.cpp with AddListener, RemoveListener, DeliverEvent, CancelSubscription, and CancelAll methods
3. Update FireboltClient.h to include EventRegistry member and OnConnectionStatusChanged method
4. Update FireboltClient.cpp to:
   - Register for transport connection status changes in constructor
   - Implement OnConnectionStatusChanged to call EventRegistry::CancelAll
   - Modify Subscribe<T> to use EventRegistry::AddListener
   - Modify BuildJsonRpcRequest to accept and serialize listen parameter
   - Update OnTransportMessage to handle subscription failures via EventRegistry::CancelSubscription
5. Update FireboltSubscription.h to:
   - Replace std::shared_ptr<ISubscriptionState> with handleId
   - Add EventRegistry& m_registry member
   - Add std::string m_event member
   - Update Unsubscribe to call registry.RemoveListener
6. Remove ISubscriptionState.h and SubscriptionState.cpp
7. Update spec-header-generator to generate event callbacks with cancelled parameter
8. Regenerate all module headers (Accessibility.h, Actions.h, Advertising.h, Device.h, Discovery.h, Display.h, Lifecycle2.h, Localization.h, Metrics.h, Network.h, Shared.h, VideoOutput.h)
9. Update integration tests to:
   - Handle cancelled parameter in event callbacks
   - Test multi-listener optimization (only one gateway call for multiple listeners)
   - Test connection disconnect cancellation
   - Test subscription failure cancellation
   - Test wire protocol compliance (listen: true/false in params)

**Rollback strategy:** If issues arise, revert to the ISubscriptionState-based implementation by restoring the removed files and reverting FireboltClient and FireboltSubscription changes. The old implementation is still in git history.

## Open Questions

None. All design decisions have been resolved and the implementation path is clear.
