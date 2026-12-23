# Spec Delta

## ADDED Requirements

### Requirement: Transports tolerate concurrent send, disconnect, and callbacks

Transport implementations SHALL be safe when `send()` is invoked concurrently
with `disconnect()` and with inbound message/status callbacks from other
threads. Clients serialize their own sends but do not serialize sends against
connection teardown, so transports must not assume `send()` and `disconnect()`
are mutually exclusive.

#### Scenario: Send races with disconnect
- **WHEN** a client thread calls `send()` while another thread (or the transport itself) initiates `disconnect()`
- **THEN** the transport returns a defined failure from `send()` or completes it safely, without crashing or corrupting state

#### Scenario: Callback during send
- **WHEN** an inbound message or connection-status callback is delivered while a `send()` is in progress
- **THEN** the transport delivers the callback safely and the in-progress send completes or fails cleanly
