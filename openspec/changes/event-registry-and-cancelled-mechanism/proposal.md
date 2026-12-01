# Proposal

## Why

The current subscription implementation does not comply with Firebolt's wire protocol expectations and lacks optimization for multiple listeners. Every subscription call sends a separate request to the gateway, even for the same event, which is inefficient. Additionally, the system lacks a mechanism to notify applications when subscriptions are cancelled due to WebSocket disconnections or subscription failures, making it difficult to clean up resources properly.

## What Changes

- Introduce EventRegistry to manage shared subscriptions per client with reference counting
- Add wire protocol compliance: send `{"listen": true}` for subscribe and `{"listen": false}` for unsubscribe
- Implement multi-listener optimization: only the first listener triggers a gateway call, subsequent listeners are added locally
- Add cancelled parameter to event callbacks: `std::function<void(const T&, bool cancelled)>`
- Deliver cancelled=true to all listeners when WebSocket disconnects or subscription fails
- Remove ISubscriptionState and SubscriptionState in favor of EventRegistry
- Update FireboltClient to register for transport connection status changes
- Update all generated module headers with new callback signature
- Regenerate headers from specs to include the cancelled parameter

## Capabilities

### New Capabilities

- `event-subscription`: Event subscription and notification mechanism with multi-listener optimization, reference counting, wire protocol compliance, and cancelled status delivery for WebSocket disconnections and subscription failures

### Modified Capabilities

None - this is a new capability covering the subscription infrastructure

## Impact

Affected code:
- `include/firebolt/core/FireboltClient.h` - Add EventRegistry, connection status callback
- `include/firebolt/common/EventRegistry.h` - New file for subscription management
- `include/firebolt/common/FireboltSubscription.h` - Change from ISubscriptionState to handleId-based approach
- `include/firebolt/common/ISubscriptionState.h` - Remove (replaced by EventRegistry)
- `src/common/src/SubscriptionState.cpp` - Remove (replaced by EventRegistry)
- `src/core/client/src/FireboltClient.cpp` - Implement EventRegistry integration and connection status handling
- All generated module headers (`include/firebolt/core/*.h`) - Update callback signatures to include cancelled parameter
- Integration tests - Update to handle cancelled parameter and test multi-listener behavior

API changes:
- Event callback signature changes from `std::function<void(const T&)>` to `std::function<void(const T&, bool cancelled)>`
- Subscribe() now optimizes gateway calls for multiple listeners
- Unsubscribe() only calls gateway on last listener
