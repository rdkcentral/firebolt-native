# Spec Delta

## ADDED Requirements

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
