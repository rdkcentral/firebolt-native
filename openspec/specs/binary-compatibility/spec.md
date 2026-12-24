# binary-compatibility Specification

## Purpose

Enables binary compatibility across library versions by applying the Pimpl pattern to all public client classes, allowing library updates without forcing consumer recompilation.

## Requirements

### Requirement: Public classes use Pimpl pattern
The system SHALL apply the Pimpl (Pointer to Implementation) pattern to all public classes in libfirebolt-core, exposing only an opaque pointer to implementation in headers.

#### Scenario: FireboltClient header exposes only Impl pointer
- **WHEN** FireboltClient.h is included
- **THEN** the header declares only struct Impl; and std::unique_ptr<Impl> m_impl;
- **AND** no private members are visible in the header

#### Scenario: Module classes use Pimpl
- **WHEN** Discovery.h, Device.h, or other module headers are included
- **THEN** each declares struct Impl; and std::unique_ptr<Impl> m_impl;
- **AND** all implementation details are hidden in the .cpp file

### Requirement: Client headers hide standard library types
The system SHALL not include standard library container types (std::unordered_map, std::mutex, std::type_index) in public headers, to avoid ABI breaks from STL version changes.

#### Scenario: No STL containers in headers
- **WHEN** public headers are inspected
- **THEN** std::unordered_map, std::mutex, std::type_index are not included
- **AND** these types are only used in .cpp implementation files

### Requirement: Client headers hide third-party dependencies
The system SHALL not include third-party library headers (nlohmann/json.hpp) in public headers, to avoid ABI breaks from dependency version mismatches.

#### Scenario: No third-party headers in public API
- **WHEN** FireboltClient.h is included
- **THEN** nlohmann/json.hpp is not included
- **AND** JSON parsing happens only in .cpp files

### Requirement: Reference members replaced with pointers
The system SHALL replace reference member variables (e.g., FireboltClient& m_client) with pointers to enable Pimpl pattern and avoid ABI restrictions on reference members.

#### Scenario: Module classes use pointer to client
- **WHEN** Discovery or Device implementation is inspected
- **THEN** the Impl struct holds FireboltClient* m_client instead of FireboltClient& m_client

### Requirement: Inline implementations moved to .cpp
The system SHALL move all inline method implementations from headers to .cpp files, to avoid ABI breaks from implementation changes.

#### Scenario: Lifecycle2 methods not inline
- **WHEN** Lifecycle2.h is inspected
- **THEN** method declarations are in the header
- **AND** method implementations are in Lifecycle2.cpp

### Requirement: Generated models are serialization structs
The system SHALL represent generated model types (LifecycleState, DeviceInfo, HdrCapabilities, etc.) as plain structs with public fields and `write(FireboltObject&)`/`read(const FireboltObject&)` methods declared in module headers, removing FireboltModel<T> CRTP entirely. JSON serialization is delegated to the public, template-free `FireboltObject` facade.

#### Scenario: Model header exposes fields and read/write declarations
- **WHEN** a generated model header (e.g., Device.h) is included
- **THEN** the model is an aggregate struct with public fields
- **AND** the header declares `write(FireboltObject&)` and `read(const FireboltObject&)` methods
- **AND** no nlohmann::json or STL container types appear in the header

#### Scenario: Model serialization goes through FireboltObject
- **WHEN** a model .cpp file is inspected
- **THEN** `write()`/`read()` delegate field (de)serialization to `FireboltObject`
- **AND** JSON parsing happens only inside `FireboltObject`'s implementation

### Requirement: FireboltModel<T> CRTP removed
The system SHALL remove the FireboltModel<T> CRTP base class entirely from the public API.

#### Scenario: No FireboltModel in public headers
- **WHEN** public headers are inspected
- **THEN** FireboltModel<T> is not included
- **AND** models do not inherit from FireboltModel

### Requirement: FireboltObject is a public serialization facade
The system SHALL keep `FireboltObject` as a public header used by model `read()`/`write()` signatures, implemented with Pimpl and explicit type overloads so that nlohmann::json and template machinery stay out of public headers.

#### Scenario: FireboltObject hides third-party dependencies
- **WHEN** FireboltObject.h is included
- **THEN** nlohmann/json.hpp is not included
- **AND** no template methods are declared in the header
- **AND** consumers may use FireboltObject for model serialization without ABI exposure to JSON internals

### Requirement: Custom operation types use Pimpl pattern
The system SHALL apply Pimpl pattern to all custom operation types (BoolOperation, StringOperation, AdvertisingIdOperation, etc.) with implementation in .cpp files.

#### Scenario: Operation type header exposes only Impl pointer
- **WHEN** an operation type header is included
- **THEN** the header declares struct Impl; and std::unique_ptr<Impl> m_impl;
- **AND** the header contains Get() and Then() method declarations
- **AND** no JSON parsing logic is visible in the header

#### Scenario: Operation type implementation parses JSON
- **WHEN** an operation type .cpp file is inspected
- **THEN** the Impl struct contains FireboltOperation member
- **AND** the Impl struct contains parsing logic (JSON to typed value)
- **AND** JSON parsing happens only in the .cpp file

### Requirement: Common operations in the common runtime
The system SHALL provide common operation types (BoolOperation, StringOperation, IntOperation, DoubleOperation, UInt64Operation) via the common runtime for reuse across modules. The `firebolt-common` target remains a STATIC build-time archive whose objects are linked into `libfirebolt-core.so` with `--whole-archive`; no `libfirebolt-common.so` is deployed.

#### Scenario: Common operation types defined in common library
- **WHEN** the common runtime headers (include/firebolt/common/) are inspected
- **THEN** BoolOperation, StringOperation, IntOperation, DoubleOperation, UInt64Operation are defined
- **AND** each uses Pimpl pattern with implementation in src/common/operations/

### Requirement: Custom operations in module headers
The system SHALL define custom operation types for module-specific return types in the same module header as the struct they operate on.

#### Scenario: Custom operation defined with its struct
- **WHEN** Advertising.h is inspected
- **THEN** AdvertisingId struct is defined
- **AND** AdvertisingIdOperation class is defined in the same header
- **AND** AdvertisingIdOperation implementation is in Advertising.cpp

### Requirement: Extension surfaces use Pimpl
Extension surface modules (e.g., NRDP, Larboard) SHALL apply the same Pimpl pattern as core modules, with implementation confined to .cpp files and each extension compiled into its own shared library with its own SO_VERSION.

#### Scenario: Extension module hides implementation
- **WHEN** an extension module header (e.g., NRDP.h) is included
- **THEN** implementation details are confined to the module .cpp file
- **AND** the module builds as a separate shared library with its own SO_VERSION

### Requirement: SO_VERSION tracks ABI changes
The system SHALL increment SO_VERSION when ABI-breaking changes are made to a library, and maintain stable SO_VERSION across ABI-compatible updates.

#### Scenario: ABI break increments SO_VERSION
- **WHEN** a change breaks binary compatibility (e.g., adds public method, changes signature)
- **THEN** the generator increments the surface's SO_VERSION file
- **AND** CMake uses the new SO_VERSION for library properties

#### Scenario: ABI-compatible update keeps SO_VERSION
- **WHEN** a change is implementation-only (e.g., bug fix, optimization)
- **THEN** SO_VERSION remains unchanged
- **AND** existing binaries continue to work
