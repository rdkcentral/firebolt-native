# Spec Delta

## ADDED Requirements

### Requirement: Client Lifecycle Hardening Standard

Every client surface SHALL adopt the hardened lifecycle pattern proven in the
crypto client: operations started after client destruction SHALL fail
immediately rather than enqueue; pending operations SHALL be failed on
disconnection and on client destruction; user callbacks SHALL run on a
dedicated dispatcher thread off the transport path with exceptions contained;
transport sends SHALL be serialized through a single sender; and client
move/destruction SHALL be memory-safe.

#### Scenario: Operation after client death fails fast
- **WHEN** an operation is requested after the owning client is destroyed
- **THEN** the operation completes with an error instead of hanging or touching freed state

#### Scenario: Pending operations fail on teardown
- **WHEN** the client is destroyed or disconnected with operations in flight
- **THEN** every pending operation completes with an error

#### Scenario: Blocking callback cannot stall the client
- **WHEN** a user callback blocks
- **THEN** transport sends and response processing for other operations continue
