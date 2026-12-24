# API Header Client Specification

## Purpose

Provides a header-only framework for generating Firebolt API interfaces that support both JSON-RPC over WebSocket and JSON-RPC wrapped in Protobuf over Unix Domain Socket, with identical user-facing APIs across both transport paths.

## Requirements

### Requirement: FireboltObject provides JSON serialization abstraction
The system SHALL provide a FireboltObject utility class that abstracts JSON representation, allowing models to serialize and deserialize without coupling to specific JSON libraries.

#### Scenario: FireboltObject serializes model fields to JSON
- **WHEN** a model writes its fields to a FireboltObject
- **THEN** the object stores the data in an internal JSON representation
- **AND** the object can be converted to a JSON string via toString()

#### Scenario: FireboltObject deserializes JSON to model fields
- **WHEN** a model reads fields from a FireboltObject
- **THEN** the object parses the internal JSON representation
- **AND** typed values are extracted via get<T>() methods

### Requirement: Subscription wrapper manages event lifetime
The system SHALL provide a FireboltSubscription class that represents an active event registration, supporting explicit unsubscription and automatic cleanup on destruction.

#### Scenario: Subscription created with listener callback
- **WHEN** application subscribes to an event
- **THEN** a FireboltSubscription is returned
- **AND** the listener callback is registered with the runtime
- **AND** the subscription remains active until unsubscribed

#### Scenario: Subscription explicitly unsubscribed
- **WHEN** application calls Unsubscribe() on a FireboltSubscription
- **THEN** the listener callback is unregistered
- **AND** no further events are delivered

### Requirement: Core client handles JSON-RPC over text transport
The system SHALL provide a FireboltClient class that accepts an IFireboltTextTransport, sends JSON-RPC requests directly as text, and returns string JSON responses. Custom operation types handle conversion to typed values.

#### Scenario: Core client sends JSON-RPC request
- **WHEN** custom operation type calls Send(method, paramsString) on FireboltClient
- **THEN** the client constructs a JSON-RPC request with method and params
- **AND** the request is sent via the text transport as a JSON string

#### Scenario: Core client receives JSON-RPC response
- **WHEN** the text transport delivers a JSON-RPC response
- **THEN** the client returns the response as a string
- **THEN** the FireboltOperation completes with the string response
- **THEN** the custom operation type parses the string to the typed value

### Requirement: Protobuf envelope defines shared RPC service types
The system SHALL provide rpc.proto with RpcService enum including RPC_SERVICE_JSON_RPC, RpcRequest, RpcResponse, and RpcHeartbeat message types for shared envelope structure.

#### Scenario: RPC service enum includes JSON-RPC service
- **WHEN** rpc.proto is compiled
- **THEN** RpcService enum contains RPC_SERVICE_JSON_RPC value
- **AND** the value can be used in RpcRequest.service field

#### Scenario: RPC request envelope wraps service-specific payload
- **WHEN** a service-specific request is created
- **THEN** RpcRequest contains request_id, service, schema_version, and payload fields
- **AND** payload is a bytes field containing the serialized service-specific message

### Requirement: Core protobuf defines JSON-RPC request and response
The system SHALL provide core.proto with CoreRequest and CoreResponse message types that represent JSON-RPC method calls and results.

#### Scenario: Core request contains JSON-RPC fields
- **WHEN** a CoreRequest message is created
- **THEN** it contains id, method, and params fields
- **AND** method and params are string fields containing JSON-RPC method name and parameters

#### Scenario: Core response contains JSON-RPC result or error
- **WHEN** a CoreResponse message is created
- **THEN** it contains id, method, result, error, and params fields
- **AND** result and error are string fields containing JSON-RPC response data
- **AND** params is a string field containing JSON-RPC notification/event parameters

### Requirement: Runtime libraries provide shared state management
The system SHALL provide shared runtime infrastructure for operation state, subscription state, and callback dispatching. This common runtime is built from the `firebolt-common` static archive and shipped inside `libfirebolt-core.so`; consumers link only `libfirebolt-core`.

#### Scenario: Common library provides operation state interface
- **WHEN** a client creates an operation
- **THEN** the operation uses IOperationState from the common runtime shipped in libfirebolt-core.so
- **AND** the state manages request lifecycle and correlation

#### Scenario: Common library provides subscription state interface
- **WHEN** a client creates a subscription
- **THEN** the subscription uses ISubscriptionState from the common runtime shipped in libfirebolt-core.so
- **AND** the state manages event registration and cleanup

### Requirement: Build system integrates protobuf code generation
The system SHALL configure CMake to find libprotobuf, use protobuf_generate_cpp macro for .proto files, and generate .pb.h and .pb.cc files in appropriate directories.

#### Scenario: Protobuf library found via CMake
- **WHEN** the project is configured with CMake
- **THEN** find_package(Protobuf) locates libprotobuf
- **AND** the protobuf compiler is available

#### Scenario: Protobuf files generate C++ headers and sources
- **WHEN** rpc.proto and core.proto are processed
- **THEN** protobuf_generate_cpp generates .pb.h and .pb.cc files
- **AND** headers are placed in include/firebolt/proto/
- **AND** sources are placed in src/proto/generated/

### Requirement: Error handling provides basic error reporting
The system SHALL provide basic error handling through FireboltResult<T> error state, with extensibility for future error classification and recovery strategies.

#### Scenario: Result contains error information on failure
- **WHEN** an operation fails
- **THEN** the FireboltResult<T> indicates failure
- **AND** the result contains error information accessible via error methods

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
- **WHEN** an application includes `<firebolt/core/Lifecycle2.h>` (or any module header)
- **THEN** the module constructor accepts `FireboltClient&`
- **AND** the same header works whether the client wraps a text or buffer transport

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
### Requirement: Operation types check JSON-RPC errors before returning typed values
The system SHALL have operation types parse the JSON-RPC error format from string responses, distinguishing success from failure before returning typed values.

#### Scenario: Operation type checks JSON-RPC error in response
- **WHEN** operation type receives a string response from FireboltOperation
- **THEN** the operation type checks if the JSON contains an "error" field
- **AND** if present, the operation type handles the error appropriately
- **AND** if absent, the operation type parses the JSON to the typed value and returns it

### Requirement: Custom operation types provide type-safe sync and async consumption
The system SHALL provide custom operation types (BoolOperation, StringOperation, AdvertisingIdOperation, etc.) that represent pending requests, supporting both callback-based async consumption with typed callbacks and blocking sync consumption returning typed values.

#### Scenario: BoolOperation provides bool-typed sync and async
- **WHEN** generated interface calls Get(timeout) on a BoolOperation
- **THEN** the call blocks until the operation completes or timeout expires
- **AND** the method returns a bool value directly
- **WHEN** generated interface calls Then(callback) on a BoolOperation
- **THEN** the callback receives a bool value when the operation completes
- **AND** the callback runs on an appropriate thread

#### Scenario: StringOperation provides string-typed sync and async
- **WHEN** generated interface calls Get(timeout) on a StringOperation
- **THEN** the call blocks until the operation completes or timeout expires
- **AND** the method returns a std::string value directly
- **WHEN** generated interface calls Then(callback) on a StringOperation
- **THEN** the callback receives a std::string value when the operation completes

#### Scenario: Custom operation (AdvertisingIdOperation) provides struct-typed sync and async
- **WHEN** generated interface calls Get(timeout) on an AdvertisingIdOperation
- **THEN** the call blocks until the operation completes or timeout expires
- **AND** the method returns an AdvertisingId struct directly
- **WHEN** generated interface calls Then(callback) on an AdvertisingIdOperation
- **THEN** the callback receives an AdvertisingId struct when the operation completes

### Requirement: Common operation types in the common runtime
The system SHALL provide common operation types (BoolOperation, StringOperation, IntOperation, DoubleOperation, UInt64Operation) via the common runtime for reuse across all modules. The types are declared in `include/firebolt/common/` and their implementations ship inside `libfirebolt-core.so`.

#### Scenario: BoolOperation reused across modules
- **WHEN** Device.GetDolbyAtmosExperienceAvailable() returns a BoolOperation
- **THEN** the BoolOperation is defined in include/firebolt/common/operations/BoolOperation.h
- **AND** the implementation is in src/common/operations/BoolOperation.cpp
- **AND** other modules can reuse the same BoolOperation

### Requirement: Custom operation types in module headers
The system SHALL provide custom operation types for module-specific return types (AdvertisingIdOperation in Advertising.h, HdrCapabilitiesOperation in Device.h) defined in the same module header as the struct they operate on.

#### Scenario: AdvertisingIdOperation defined in Advertising.h
- **WHEN** Advertising.Advertisingid() returns an AdvertisingIdOperation
- **THEN** the AdvertisingIdOperation class is defined in Advertising.h
- **AND** the AdvertisingId struct is also defined in Advertising.h
- **AND** the implementation is in Advertising.cpp with Pimpl pattern

### Requirement: All operation types follow Pimpl pattern
The system SHALL ensure all operation types (common and custom) use Pimpl pattern with implementation in .cpp files for ABI stability.

#### Scenario: Operation type has Pimpl implementation
- **WHEN** an operation type is defined
- **THEN** the header declares struct Impl; and std::unique_ptr<Impl>
- **THEN** the .cpp file contains the Impl struct with FireboltOperation member
- **THEN** parsing logic (JSON to typed value) is in the .cpp file, not exposed in header

### Requirement: Generated interfaces use custom operation types
The system SHALL generate interface headers that expose methods returning custom operation types (BoolOperation, StringOperation, AdvertisingIdOperation, etc.) instead of generic FireboltOperation.

#### Scenario: Generated interface returns BoolOperation
- **WHEN** generated interface defines a method returning bool
- **THEN** the method returns BoolOperation
- **AND** consumers can call op.Get() to get bool synchronously
- **AND** consumers can call op.Then([](bool) {...}) to get bool asynchronously

#### Scenario: Generated interface returns custom operation
- **WHEN** generated interface defines a method returning a struct
- **THEN** the method returns a custom operation type (e.g., AdvertisingIdOperation)
- **AND** consumers can call op.Get() to get the struct synchronously
- **AND** consumers can call op.Then([](const Struct&) {...}) to get the struct asynchronously

### Requirement: Client library provides implementation
The system SHALL provide libfirebolt-core.so with implementation for text transport, sharing common runtime infrastructure.

#### Scenario: Core client library links to common runtime
- **WHEN** libfirebolt-core.so is built
- **THEN** it links to libfirebolt-core.so, which embeds the common runtime objects
- **AND** it implements FireboltClient with text-transport-specific logic
- **AND** all public classes use Pimpl pattern for ABI stability

