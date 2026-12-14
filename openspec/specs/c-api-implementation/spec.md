# C API Implementation Specification

## Purpose

Provides ABI-stable C API wrappers over existing C++ FireboltClient and transport implementations, enabling binary compatibility across library updates without requiring application recompilation.

## Requirements

### Requirement: C client creates from transport handle
The system SHALL create a C client instance from a C transport handle by reusing the existing C++ FireboltClient implementation.

#### Scenario: Successful client creation
- **WHEN** caller provides a valid text transport handle
- **THEN** system creates a C client handle
- **AND** system stores the C++ FireboltClient instance in the handle map
- **AND** system returns a non-null client handle

#### Scenario: Invalid transport handle
- **WHEN** caller provides an invalid or null transport handle
- **THEN** system returns null client handle

### Requirement: C client destroys and cleans up
The system SHALL destroy a C client handle and clean up the associated C++ FireboltClient instance.

#### Scenario: Successful client destruction
- **WHEN** caller provides a valid client handle to destroy
- **THEN** system deletes the C++ FireboltClient instance
- **AND** system removes the handle from the handle map

#### Scenario: Invalid client handle
- **WHEN** caller provides an invalid or null client handle to destroy
- **THEN** system performs no operation

### Requirement: C client sends blocking JSON-RPC request
The system SHALL send a JSON-RPC request through the C++ FireboltClient and return the result after blocking for completion.

#### Scenario: Successful blocking send
- **WHEN** caller provides a valid client handle, method name, and params JSON
- **THEN** system calls C++ FireboltClient::Send with the method and params
- **AND** system blocks until the operation completes or timeout expires
- **AND** system returns a result handle with the response data
- **AND** system returns non-zero result handle on success

#### Scenario: Send timeout
- **WHEN** the operation does not complete within the specified timeout
- **THEN** system returns zero result handle to indicate timeout

#### Scenario: Send error
- **WHEN** the JSON-RPC request fails
- **THEN** system returns zero result handle to indicate error

### Requirement: C transport creates WebSocket transport
The system SHALL create a C text transport handle by instantiating the existing C++ WebSocketTransport implementation.

#### Scenario: Successful WebSocket transport creation
- **WHEN** caller requests a text transport
- **THEN** system creates a C++ WebSocketTransport instance
- **AND** system stores the instance in the transport handle map
- **AND** system returns a non-null transport handle

### Requirement: C transport opens connection
The system SHALL open the transport connection by calling the C++ transport's open method.

#### Scenario: Successful connection open
- **WHEN** caller provides a valid transport handle and calls open
- **THEN** system calls the C++ transport's open method
- **AND** system returns true on successful connection

#### Scenario: Connection open failure
- **WHEN** the C++ transport fails to open
- **THEN** system returns false

### Requirement: C interface creates from client handle
The system SHALL create a C interface handle by retrieving the C++ interface instance from the FireboltClient.

#### Scenario: Successful interface creation
- **WHEN** caller provides a valid client handle
- **THEN** system retrieves the C++ interface from FireboltClient::GetInterface
- **AND** system stores the interface instance in the interface handle map
- **AND** system returns a non-null interface handle

### Requirement: C interface method calls C++ implementation
The system SHALL call the C++ interface method and convert the result to a C struct.

#### Scenario: Structured response conversion
- **WHEN** caller calls an interface method that returns a structured result
- **THEN** system calls the corresponding C++ method
- **AND** system blocks for the operation result
- **AND** system converts C++ model fields to C struct fields
- **AND** system fills the output C struct pointer
- **AND** system returns true on success

#### Scenario: Enum conversion
- **WHEN** the C++ result contains enum values
- **THEN** system converts C++ enum to C enum or string representation
- **AND** system stores the converted value in the C struct

#### Scenario: Array conversion
- **WHEN** the C++ result contains an array field
- **THEN** system converts std::vector to comma-separated string
- **AND** system stores the string in the C struct field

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

### Requirement: Handle management uses opaque handles
The system SHALL use opaque handles (void*) for all C API objects to maintain ABI stability.

#### Scenario: Handle creation
- **WHEN** a new object is created
- **THEN** system generates a unique handle ID
- **AND** system maps the handle to the C++ object
- **AND** system returns the handle as void*

#### Scenario: Handle lookup
- **WHEN** a handle is provided to any API function
- **THEN** system looks up the C++ object from the handle map
- **AND** system returns error if handle is not found

### Requirement: Error handling returns boolean status
The system SHALL return boolean status for all operations that can fail.

#### Scenario: Operation success
- **WHEN** an operation completes successfully
- **THEN** system returns true

#### Scenario: Operation failure
- **WHEN** an operation fails
- **THEN** system returns false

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
