# Client Request Lifecycle Specification

## Purpose

Defines the lifecycle, threading, and completion guarantees of `FireboltClient`
requests and `FireboltOperation` handles: pending operations must always reach a
terminal state, user callbacks must not run on transport threads or escape into
transport code, and client move/destruction must be safe.

## Requirements

### Requirement: Pending requests fail on disconnect

When the transport reports a disconnection, the system SHALL complete every
pending request with an error response rather than leaving it queued. Pending
requests SHALL NOT be completed successfully by responses received after the
disconnection.

#### Scenario: Disconnect fails in-flight requests
- **WHEN** a request is pending and the transport reports disconnection
- **THEN** the operation completes with an error and blocking waits return promptly

#### Scenario: Late response after disconnect is discarded
- **WHEN** a response arrives for a request that was failed by disconnect
- **THEN** the response is discarded and does not complete any other operation

### Requirement: Pending requests fail on client shutdown

When the client is shut down or destroyed, the system SHALL complete every
pending request with an error response. Requests initiated after shutdown SHALL
return an immediately-failed operation without registering pending state or
sending on the transport.

#### Scenario: Shutdown fails in-flight requests
- **WHEN** the client is destroyed while requests are pending
- **THEN** each pending operation completes with an error instead of hanging

#### Scenario: Send after shutdown fails fast
- **WHEN** `Send()` is called after `shutdown()`
- **THEN** the returned operation is already complete with an error and no transport send is attempted

### Requirement: Operation callbacks are standalone and lifetime-safe

An error callback registered without a success callback SHALL still be invoked
on failure. Completion dispatch SHALL NOT dereference a destroyed operation
handle; the underlying state SHALL remain valid until the response arrives or
the client is destroyed.

#### Scenario: OnError without Then
- **WHEN** only an error callback is registered and the operation fails
- **THEN** the error callback is invoked with the error

#### Scenario: Operation handle destroyed before response
- **WHEN** the `FireboltOperation` handle is destroyed while the request is pending
- **THEN** the late response completes the underlying state without accessing freed memory

### Requirement: Cancelling an operation removes it from pending state

Cancelling an operation SHALL mark it complete and remove it from the client's
pending-request tracking so a subsequently arriving response cannot complete it
or be misattributed to another request.

#### Scenario: Response after cancel is ignored
- **WHEN** an operation is cancelled and its response later arrives
- **THEN** the response is discarded and does not affect other pending operations

### Requirement: User callbacks run off the transport thread

Success and error callbacks SHALL be invoked on a dedicated dispatcher thread,
never inline on the transport receive or send path, so a blocking callback
cannot stall response processing or transport sends. A single dispatcher SHALL
preserve per-operation callback ordering.

#### Scenario: Blocking callback does not stall transport
- **WHEN** a user callback blocks
- **THEN** subsequent responses continue to be processed and delivered

### Requirement: Callback exceptions are contained

Exceptions thrown by user callbacks SHALL be caught at the dispatch boundary
and SHALL NOT propagate into transport callbacks, dispatcher threads, or other
operations.

#### Scenario: Throwing callback does not crash
- **WHEN** a user callback throws an exception of any type
- **THEN** the exception is contained and other operations continue normally

### Requirement: Transport sends are serialized

Requests SHALL be transmitted through a single ordered send path so concurrent
`Send()` calls cannot interleave bytes on the transport, and a blocking
`transport->send()` SHALL NOT stall the calling thread or other operations.

#### Scenario: Concurrent sends preserve request integrity
- **WHEN** multiple threads call `Send()` concurrently
- **THEN** each request is transmitted as a complete, uncorrupted message

### Requirement: Operations may be initiated from callbacks

Issuing `Send()` or `Subscribe()` from inside a completion or event callback
SHALL work identically to issuing it from any other thread: the new operation
is registered, transmitted in order, and completed normally.

#### Scenario: Send inside Then callback
- **WHEN** a `Then` callback calls `Send()` for a follow-up request
- **THEN** the follow-up operation is transmitted and completes normally

#### Scenario: Subscribe inside event callback
- **WHEN** an event listener calls `Subscribe()` for another event
- **THEN** the new subscription is registered and receives subsequent events

### Requirement: Timed-out waits leave the operation pending

A blocking wait that expires SHALL leave the operation incomplete: it remains
eligible for later completion, `IsCompleted()` stays false, and no error is
recorded. Timeout SHALL be distinguishable from operation failure.

#### Scenario: Get timeout keeps operation pending
- **WHEN** a blocking wait times out and the response later arrives
- **THEN** the operation completes normally with the response

#### Scenario: Timeout is not an error
- **WHEN** a blocking wait times out
- **THEN** `IsCompleted()` is false and `HasError()` is false

### Requirement: Client move and destruction are safe

Moving a `FireboltClient` SHALL leave the moved-from object in a safe state
whose destruction does not crash, and transport callbacks SHALL NOT reference
the moved-from object. Destroying a client SHALL wait for or safely detach any
in-flight transport callbacks.

#### Scenario: Moved-from client destruction
- **WHEN** a `FireboltClient` is moved and the moved-from object is destroyed
- **THEN** destruction completes without crashing and no callback touches the moved-from object
