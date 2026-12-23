# Event Subscription Specification

## Purpose

Manages event subscriptions with multi-listener optimization, wire protocol compliance, and automatic cancellation notification for connection failures.

## Requirements

### Requirement: System optimizes gateway calls for multiple listeners
The system SHALL only send a subscribe request to the gateway for the first listener on an event. Subsequent listeners for the same event SHALL be added locally without a gateway call.

#### Scenario: First listener triggers gateway call
- **WHEN** a client subscribes to an event with the first listener
- **THEN** the system sends a subscribe request to the gateway
- **AND** the system marks the event as gateway-subscribed

#### Scenario: Subsequent listeners skip gateway call
- **WHEN** a client subscribes to an event that already has active listeners
- **THEN** the system adds the listener locally
- **AND** the system does not send a subscribe request to the gateway

### Requirement: System sends unsubscribe only on last listener
The system SHALL only send an unsubscribe request to the gateway when the last listener for an event is removed. Earlier unsubscribes SHALL only remove the local listener.

#### Scenario: Last listener triggers gateway unsubscribe
- **WHEN** the last listener for an event unsubscribes
- **THEN** the system sends an unsubscribe request to the gateway
- **AND** the system removes the event from the registry

#### Scenario: Non-last listener skips gateway call
- **WHEN** a listener unsubscribes but other listeners remain active
- **THEN** the system removes only that listener locally
- **AND** the system does not send an unsubscribe request to the gateway

### Requirement: Subscribe requests include listen parameter
The system SHALL send subscribe requests with params containing `{"listen": true}` to comply with Firebolt wire protocol.

#### Scenario: Subscribe request format
- **WHEN** sending a subscribe request to the gateway
- **THEN** the request params object contains `"listen": true`

### Requirement: Unsubscribe requests include listen parameter
The system SHALL send unsubscribe requests with params containing `{"listen": false}` to comply with Firebolt wire protocol.

#### Scenario: Unsubscribe request format
- **WHEN** sending an unsubscribe request to the gateway
- **THEN** the request params object contains `"listen": false`

### Requirement: System checks result field for subscription success
The system SHALL check for a result field in the subscription response to determine if the subscribe or unsubscribe succeeded.

#### Scenario: Subscribe success
- **WHEN** the gateway responds to a subscribe request with a result field
- **THEN** the system marks the subscription as active

#### Scenario: Subscribe failure
- **WHEN** the gateway responds to a subscribe request with an error field
- **THEN** the system removes all listeners for that event
- **AND** the system delivers cancelled=true to all listeners

### Requirement: Event callbacks receive cancelled parameter
The system SHALL provide a boolean cancelled parameter to all event callbacks to indicate platform-initiated cancellation.

#### Scenario: Normal event delivery
- **WHEN** an event notification is received from the gateway
- **THEN** all active listeners receive the event payload
- **AND** all active listeners receive cancelled=false

### Requirement: WebSocket disconnect triggers cancellation
The system SHALL deliver cancelled=true to all active event listeners when the WebSocket connection is lost.

#### Scenario: Disconnect cancels all subscriptions
- **WHEN** the WebSocket transport reports a disconnection
- **THEN** the system delivers cancelled=true to all active event listeners
- **AND** the system removes all subscriptions from the registry

### Requirement: Subscription failure triggers cancellation
The system SHALL deliver cancelled=true to all listeners for an event when the subscribe request fails.

#### Scenario: Subscribe failure cancels listeners
- **WHEN** a subscribe request fails with an error response
- **THEN** the system delivers cancelled=true to all listeners for that event
- **AND** the system removes the event from the registry

### Requirement: Reference counting is per-client
The system SHALL maintain separate listener counts and callback lists for each FireboltClient instance.

#### Scenario: Separate clients have separate subscriptions
- **WHEN** two different FireboltClient instances subscribe to the same event
- **THEN** each client maintains its own listener count
- **AND** each client sends its own subscribe request to the gateway

### Requirement: Event registry manages subscription state
The system SHALL use an EventRegistry to track shared subscriptions, listener counts, and individual callbacks per client.

#### Scenario: Registry tracks listener count
- **WHEN** listeners are added or removed
- **THEN** the EventRegistry updates the listener count for the event
- **AND** the EventRegistry determines whether a gateway call is needed

#### Scenario: Registry stores callbacks
- **WHEN** a listener is added
- **THEN** the EventRegistry stores the callback with a unique handle ID
- **AND** the EventRegistry can deliver events to all active callbacks

### Requirement: System routes events through event registry
The system SHALL deliver event notifications from the gateway to all active listeners through the EventRegistry.

#### Scenario: Event delivery to multiple listeners
- **WHEN** an event notification is received
- **THEN** the EventRegistry delivers the event to all active callbacks
- **AND** each callback receives the event payload with cancelled=false

### Requirement: Subscription state is safe for concurrent access

Subscription handles SHALL be safe to query (`IsActive`) and destroy
(`Unsubscribe`) concurrently from multiple threads, including self-unsubscribe
from within an event callback. Concurrent unsubscribe calls SHALL be idempotent.

#### Scenario: Concurrent unsubscribe and isActive
- **WHEN** one thread calls `Unsubscribe()` while another calls `IsActive()`
- **THEN** both complete without data races and report consistent results

#### Scenario: Double unsubscribe is idempotent
- **WHEN** `Unsubscribe()` is called twice on the same handle
- **THEN** the second call reports failure or no-ops without corrupting state

### Requirement: No gateway traffic after client shutdown

Once the client has been shut down, subscription teardown SHALL NOT emit
subscribe or unsubscribe requests on the transport.

#### Scenario: Unsubscribe after shutdown sends nothing
- **WHEN** a subscription is destroyed after the client is shut down
- **THEN** no unsubscribe request is sent on the transport
