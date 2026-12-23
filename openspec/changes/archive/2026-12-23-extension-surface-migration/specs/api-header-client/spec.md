# Spec Delta

## ADDED Requirements

### Requirement: Client owns module interface instances
The system SHALL provide a `FireboltClient::GetInterface` mechanism that creates and caches module interface instances keyed by interface type. Instances SHALL be owned by the client and destroyed when the client is destroyed, and concurrent calls SHALL be thread-safe.

#### Scenario: Same client returns same instance
- **WHEN** `GetInterface` is called multiple times on the same `FireboltClient`
- **THEN** the same cached instance is returned

#### Scenario: Different clients get different instances
- **WHEN** `GetInterface` is called on two different `FireboltClient` instances
- **THEN** each client returns its own distinct interface instance

#### Scenario: Instances die with the client
- **WHEN** a `FireboltClient` is destroyed
- **THEN** all interface instances it owned are destroyed
- **AND** no static per-module instance cache retains references to the dead client

#### Scenario: Concurrent access is safe
- **WHEN** `GetInterface` is called concurrently from multiple threads on the same client
- **THEN** exactly one instance per interface type is created and all callers receive it
