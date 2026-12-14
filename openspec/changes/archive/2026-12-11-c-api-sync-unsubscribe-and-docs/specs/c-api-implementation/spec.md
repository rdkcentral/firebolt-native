# Spec Delta

## MODIFIED Requirements

### Requirement: C interface event subscribes to C++ event
The system SHALL subscribe to C++ events and invoke C callbacks when events are delivered.

#### Scenario: Event subscription
- **WHEN** caller provides an interface handle, event callback, and user data
- **THEN** system calls C++ Subscribe with a lambda wrapper
- **AND** system stores the C callback and user data
- **AND** system returns a firebolt_subscription_handle_t handle

#### Scenario: Event delivery
- **WHEN** C++ event callback is invoked with event data
- **THEN** system converts C++ model to C struct
- **AND** system invokes the C callback with the C struct
- **AND** system passes the cancelled flag and user data

#### Scenario: Event cancellation
- **WHEN** the subscription is cancelled
- **THEN** system invokes the C callback with cancelled=true
- **AND** system cleans up the callback and user data

## ADDED Requirements

### Requirement: Interface event subscription returns subscription handle
The system SHALL return a `firebolt_subscription_handle_t` from interface-level event subscription methods, enabling use of the generic unsubscribe mechanism.

#### Scenario: Event subscription returns subscription handle
- **WHEN** caller calls an interface event subscription method
- **THEN** system returns a firebolt_subscription_handle_t
- **AND** the handle maps directly to the C++ FireboltSubscription object
- **AND** the handle can be used with firebolt_subscription_unsubscribe()

#### Scenario: Invalid interface handle returns null
- **WHEN** caller provides an invalid interface handle to event subscription
- **THEN** system returns null subscription handle

### Requirement: Interface events support unsubscribe
The system SHALL support unsubscribing from interface-level events using the generic `firebolt_subscription_unsubscribe()` function.

#### Scenario: Successful unsubscribe
- **WHEN** caller calls firebolt_subscription_unsubscribe() with a valid subscription handle
- **THEN** system calls C++ FireboltSubscription::Unsubscribe()
- **AND** system removes the listener from the EventRegistry
- **AND** system sends gateway unsubscribe request if this is the last listener

#### Scenario: Unsubscribe after destroy
- **WHEN** caller calls firebolt_subscription_destroy() on a subscription
- **THEN** system deletes the C++ FireboltSubscription object
- **AND** RAII destructor calls Unsubscribe() if not already called

#### Scenario: Invalid subscription handle
- **WHEN** caller calls firebolt_subscription_unsubscribe() with null or invalid handle
- **THEN** system performs no operation
