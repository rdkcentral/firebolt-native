# Spec Delta

## MODIFIED Requirements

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

### Requirement: Common operation types in libfirebolt-common
The system SHALL provide common operation types (BoolOperation, StringOperation, IntOperation, DoubleOperation, UInt64Operation) in libfirebolt-common for reuse across all modules.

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

### Requirement: Result wrapper provides error-safe value access
The system SHALL provide generated interfaces that parse JSON-RPC error format from string responses within operation types, distinguishing success from failure before returning typed values.

#### Scenario: Operation type checks JSON-RPC error in response
- **WHEN** operation type receives a string response from FireboltOperation
- **THEN** the operation type checks if the JSON contains an "error" field
- **AND** if present, the operation type handles the error appropriately
- **AND** if absent, the operation type parses the JSON to the typed value and returns it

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

### Requirement: Runtime libraries provide shared state management
The system SHALL provide libfirebolt-common.so with shared runtime infrastructure for operation state, subscription state, and callback dispatching, usable by the core client.

#### Scenario: Common library provides operation state interface
- **WHEN** a client creates an operation
- **THEN** the operation uses IOperationState from libfirebolt-common.so
- **AND** the state manages request lifecycle and correlation

#### Scenario: Common library provides subscription state interface
- **WHEN** a client creates a subscription
- **THEN** the subscription uses ISubscriptionState from libfirebolt-common.so
- **AND** the state manages event registration and cleanup

### Requirement: Client library provides implementation
The system SHALL provide libfirebolt-core.so with implementation for text transport, sharing common runtime infrastructure.

#### Scenario: Core client library links to common runtime
- **WHEN** libfirebolt-core.so is built
- **THEN** it links to libfirebolt-common.so
- **AND** it implements FireboltClient with text-transport-specific logic
- **AND** all public classes use Pimpl pattern for ABI stability

## REMOVED Requirements

### Requirement: Common model framework uses CRTP for header-only type safety
**Reason**: FireboltModel<T> CRTP removed entirely — models now use Pimpl with typed accessor methods
**Migration**: Models are compiled into the library with opaque implementation and public typed accessors

### Requirement: Operation wrapper provides async and sync consumption
**Reason**: Replaced with custom operation types that provide type-safe sync and async consumption
**Migration**: Generated interfaces return custom operation types (BoolOperation, StringOperation, etc.) instead of generic FireboltOperation

### Requirement: Result wrapper provides error-safe value access
**Reason**: Custom operation types parse JSON-RPC error format directly from string responses and return typed values
**Migration**: Operation types check for "error" field in JSON string before returning typed value

### Requirement: Core client handles JSON-RPC over text transport
**Reason**: Updated to return string responses which custom operation types convert to typed values
**Migration**: Custom operation types parse string response to typed value

### Requirement: Secure client wraps JSON-RPC in Protobuf envelope
**Reason**: Secure client is out of scope for this change
**Migration**: Secure client will be addressed in a separate change
