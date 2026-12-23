# Spec Delta

## ADDED Requirements

### Requirement: Unified client supports pluggable transports
The system SHALL provide a single `FireboltClient` class that accepts either an `IFireboltTextTransport` or an `IFireboltBufferTransport` via constructor injection. When constructed with a buffer transport, the client SHALL internally wrap outgoing JSON-RPC requests in the protobuf RPC envelope and unwrap incoming envelopes before JSON-RPC processing, presenting the same string-based `Send`/`Subscribe` interface in both modes.

#### Scenario: Client constructed with text transport
- **WHEN** `FireboltClient` is constructed with an `IFireboltTextTransport`
- **THEN** JSON-RPC requests are sent as text strings directly
- **AND** text responses are processed as JSON-RPC without envelope handling

#### Scenario: Client constructed with buffer transport
- **WHEN** `FireboltClient` is constructed with an `IFireboltBufferTransport`
- **THEN** outgoing JSON-RPC requests are wrapped in the `RpcRequest` protobuf envelope before sending
- **AND** incoming `RpcResponse` envelopes are unwrapped to extract the JSON-RPC payload before processing
- **AND** callers observe identical `Send`/`Subscribe` behavior regardless of transport

#### Scenario: Single routing core for both transports
- **WHEN** responses or event notifications arrive on either transport
- **THEN** the same pending-request correlation, subscription ACK handling, and event routing logic applies
- **AND** no transport-specific routing code paths exist in module interfaces

### Requirement: Single interface tree per module
The system SHALL provide one set of generated module interface headers under `firebolt/core/` that work with `FireboltClient` regardless of which transport the client was constructed with. No parallel `firebolt/secure/` interface tree SHALL exist.

#### Scenario: Module header works with any transport-backed client
- **WHEN** an application includes `<firebolt/core/Lifecycle.h>` (or any module header)
- **THEN** the module constructor accepts `FireboltClient&`
- **AND** the same header works whether the client wraps a text or buffer transport

## REMOVED Requirements

### Requirement: Secure client wraps JSON-RPC in Protobuf envelope
**Reason**: The protobuf envelope becomes an internal transport codec of the unified `FireboltClient` rather than a separate client API.
**Migration**: Construct `FireboltClient` with an `IFireboltBufferTransport`; envelope wrapping is handled internally. `FireboltSecureClient` and `EnvelopeWrapper` public surface are removed.

### Requirement: Generated interfaces use identical API surface across paths
**Reason**: With a single transport-polymorphic client there is only one interface path; the core/secure duplication is eliminated.
**Migration**: Use the single `firebolt/core/` interface tree; delete `firebolt/secure/core/` headers.

### Requirement: Client libraries provide path-specific implementations
**Reason**: One client library (`libfirebolt-core`) now serves both transport paths; `libfirebolt-secure-client` is no longer needed.
**Migration**: Link only `libfirebolt-core`; secure transport support ships via `transports/secure` and the unified client constructor.
