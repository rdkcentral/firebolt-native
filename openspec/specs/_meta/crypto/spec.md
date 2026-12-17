# Crypto Implementation Standards

## Purpose

Defines implementation standards and patterns for the Firebolt Crypto Client to ensure ABI compatibility, versioning support, and consistent architectural patterns across all crypto implementations.

## Requirements

### Requirement: Pimpl Pattern for ABI Compatibility
All crypto client implementations SHALL use the Pimpl (Pointer to Implementation) pattern to hide implementation details from the public interface. The public header SHALL NOT expose internal implementation classes, members, or dependencies that could break ABI compatibility across releases.

#### Scenario: Public header contains no implementation details
- **WHEN** a developer examines the public crypto header files
- **THEN** the header contains only interface declarations, forward declarations, and standard library types
- **AND** no implementation-specific details are exposed

#### Scenario: Implementation class is hidden from public API
- **WHEN** the crypto client class is used by consumers
- **THEN** consumers cannot access or depend on implementation-specific members
- **AND** changes to the implementation do not require recompilation of consumer code

### Requirement: Versioned Namespace and Interface Inheritance
Crypto client implementations SHALL use versioned namespaces (e.g., `firebolt::crypto::v1`) and provide versioned interface classes (e.g., `IFireboltCrypto`). Future versions SHALL inherit from previous versions to maintain backward compatibility.

#### Scenario: Version 1 interface is complete
- **WHEN** the version 1 interface is examined
- **THEN** it contains all methods defined in the crypto.proto specification
- **AND** it uses C++-friendly type names and error handling

#### Scenario: Future version inherits from previous version
- **WHEN** a version 2 interface is created
- **THEN** it inherits from version 1 interface
- **AND** new methods are added without breaking existing method signatures
- **AND** existing consumers can continue to use version 1 interface without modification

### Requirement: Operation Pattern with Base Class and Typed Subclasses
Crypto operations SHALL follow a non-templated base class pattern with typed subclasses for each operation type. The base class SHALL provide common functionality for async callbacks, error handling, and sync waiting.

#### Scenario: Operation base class provides common functionality
- **WHEN** an operation is created
- **THEN** it inherits from the common operation base class
- **AND** it provides `Then()` method for async result callback
- **AND** it provides `OnError()` method for error callback
- **AND** it provides `get()` method for synchronous waiting with timeout

#### Scenario: Typed operation subclass provides type-safe result
- **WHEN** a specific operation (e.g., LoadKeyOperation) is used
- **THEN** the `Then()` method accepts a callback with the specific result type
- **AND** the result type matches the operation's expected output
- **AND** type safety is enforced at compile time

### Requirement: Shared Buffer Management with Manual and RAII Support
Crypto client SHALL expose shared buffer management to callers, supporting both manual close operations and automatic close via RAII (destructor). Shared buffers SHALL be used for large data transfers to avoid socket buffering overhead.

#### Scenario: Shared buffer can be manually closed
- **WHEN** a caller creates a shared buffer
- **THEN** the caller can explicitly call `close()` to release resources
- **AND** subsequent operations on the buffer will fail appropriately

#### Scenario: Shared buffer auto-closes on destruction
- **WHEN** a shared buffer object goes out of scope without explicit close
- **THEN** the destructor automatically closes the buffer
- **AND** resources are properly released

#### Scenario: Shared buffer supports data region access
- **WHEN** a shared buffer is mapped
- **THEN** the caller can access the data via `data()` pointer
- **AND** the caller can create `BufferRegion` objects with offset and length
- **AND** the caller can write data to the buffer before performing crypto operations

### Requirement: Error Handling with Versioned Enum
Crypto error handling SHALL use a versioned enum class that closely matches the protobuf error codes. Errors SHALL be abstracted from protobuf types and exposed as C++-friendly enum values.

#### Scenario: Error enum matches protobuf values
- **WHEN** the error enum is examined
- **THEN** it contains all error codes from crypto.proto
- **AND** the numeric values match the protobuf enum values
- **AND** the enum is scoped within the versioned namespace

#### Scenario: Error enum provides string representation
- **WHEN** an error code is converted to string
- **THEN** it returns a human-readable description
- **AND** the description matches the protobuf documentation

### Requirement: Protobuf Adapter Layer
Crypto client implementations SHALL include an adapter layer that converts between public C++ types and protobuf types. The adapter SHALL handle serialization/deserialization transparently to callers.

#### Scenario: Adapter converts request types to protobuf
- **WHEN** a public request type is passed to an operation
- **THEN** the adapter converts it to the corresponding protobuf message
- **AND** the protobuf message is sent over the transport
- **AND** the caller is unaware of protobuf details

#### Scenario: Adapter converts protobuf response to public types
- **WHEN** a protobuf response is received
- **THEN** the adapter converts it to the corresponding public result type
- **AND** the result is delivered to the caller via callback or sync return
- **AND** protobuf types are not exposed to callers

### Requirement: Header Organization by Version
Crypto client headers SHALL be organized by version in a dedicated directory structure. Each version SHALL have separate headers for types, errors, interface, operations, and shared buffer management.

#### Scenario: Headers are organized by version
- **WHEN** the crypto client headers are examined
- **THEN** they are located in versioned directories (e.g., `include/firebolt/crypto/v1/`)
- **AND** types, errors, interface, operations, and shared buffer have separate headers
- **AND** the main client header is at the top level

#### Scenario: Version headers can be included independently
- **WHEN** a consumer includes only the v1 interface header
- **THEN** it can use v1 functionality without including v2 headers
- **AND** version dependencies are clearly separated

### Requirement: Interface Retrieval with Client Lifetime
The crypto client SHALL provide access to versioned interfaces via `getCryptoInterface()` methods. The returned interface SHALL become invalid when the client is destroyed.

#### Scenario: Interface is retrieved and cached
- **WHEN** `getCryptoInterface()` is called
- **THEN** it returns a `std::shared_ptr` to the versioned interface
- **AND** subsequent calls return the same cached instance
- **AND** the interface is thread-safe for concurrent access

#### Scenario: Interface becomes invalid on client destruction
- **WHEN** the crypto client is destroyed
- **THEN** any previously returned interface becomes invalid
- **AND** attempts to use the interface will fail appropriately
- **AND** the interface does not outlive the client

### Requirement: No Dependency on firebolt-common Templates
Crypto client implementations SHALL NOT depend on firebolt-common template-based or header-only implementations. The client SHALL provide its own minimal async abstraction.

#### Scenario: Client has no firebolt-common dependency
- **WHEN** the crypto client implementation is examined
- **THEN** it does not include or link against firebolt-common headers
- **AND** it provides its own operation and async handling
- **AND** it does not use firebolt-common template classes

#### Scenario: Client provides minimal async abstraction
- **WHEN** async operations are used
- **THEN** the client provides its own operation base class
- **AND** it does not rely on external async libraries
- **AND** the async pattern is self-contained
