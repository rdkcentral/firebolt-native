# c-api-implementation-generator Specification

## Purpose

Automates generation of C++ wrapper implementations for Firebolt C API interfaces from existing C headers and C++ core interfaces, scaling validated patterns across all pending interfaces.

## Requirements

### Requirement: Generator reads C headers and C++ interfaces
The system SHALL parse C header files from `include/firebolt/c/` and C++ interface headers from `include/firebolt/core/` to extract function signatures, type definitions, and interface methods.

#### Scenario: Successful header parsing
- **WHEN** generator processes a C header file
- **THEN** system extracts interface handle type, function declarations, and struct definitions
- **AND** system stores extracted information for code generation

#### Scenario: C++ interface method extraction
- **WHEN** generator processes a C++ interface header
- **THEN** system extracts method signatures, return types, and parameter types
- **AND** system maps C++ types to corresponding C types

### Requirement: Generator generates handle management code
The system SHALL generate handle management code including global handle maps, mutex protection, and incrementing handle IDs following the pattern validated in the pilot.

#### Scenario: Global handle map generation
- **WHEN** generator processes an interface
- **THEN** system generates `std::unordered_map` for interface handles
- **AND** system generates mutex protection for thread safety
- **AND** system generates incrementing handle ID counter

#### Scenario: Create function generation
- **WHEN** generator processes interface create function
- **THEN** system generates code to call `GetInterface<T>` on C++ client
- **AND** system generates code to store interface in handle map
- **AND** system returns non-null handle on success

#### Scenario: Destroy function generation
- **WHEN** generator processes interface destroy function
- **THEN** system generates code to remove handle from map
- **AND** system performs no operation for invalid handles

### Requirement: Generator generates type conversion code
The system SHALL generate type conversion code that maps C++ model fields to C struct fields, including enum casting and array-to-string conversion.

#### Scenario: Primitive type conversion
- **WHEN** C++ method returns a primitive type
- **THEN** system generates direct assignment to C struct field
- **AND** system generates appropriate C type mapping

#### Scenario: Enum conversion
- **WHEN** C++ method returns an enum value
- **THEN** system generates static_cast to C enum value
- **AND** system maps C++ enum values to C enum representation

#### Scenario: Array to string conversion
- **WHEN** C++ method returns an array
- **THEN** system generates code to join array elements to comma-separated string
- **AND** system stores result in C struct string field

#### Scenario: Struct conversion
- **WHEN** C++ method returns a structured object
- **THEN** system generates field-by-field conversion to C struct
- **AND** system handles nested objects as opaque handles

### Requirement: Generator generates async callback wrappers
The system SHALL generate async callback wrappers that invoke C callbacks with type-converted results and error information.

#### Scenario: Method callback generation
- **WHEN** generator processes an async method
- **THEN** system generates wrapper that calls C++ method with lambda
- **AND** system generates code to convert C++ result to C struct
- **AND** system invokes C callback with result storage and error information

#### Scenario: Error handling in callbacks
- **WHEN** C++ operation fails
- **THEN** system generates code to fill firebolt_error_t structure
- **AND** system invokes C callback with error information

### Requirement: Generator generates event subscription wrappers
The system SHALL generate event subscription wrappers that register C++ event callbacks and invoke C callbacks with event data.

#### Scenario: Event subscription generation
- **WHEN** generator processes an event subscription function
- **THEN** system generates code to call C++ Subscribe with lambda wrapper
- **AND** system generates code to store C callback and user data
- **AND** system returns non-zero subscription handle

#### Scenario: Event delivery callback
- **WHEN** C++ event callback is invoked
- **THEN** system generates code to convert C++ event model to C struct
- **AND** system invokes C callback with event storage
- **AND** system passes cancelled flag and user data

#### Scenario: Event cancellation handling
- **WHEN** subscription is cancelled
- **THEN** system generates code to invoke C callback with cancelled=true
- **AND** system cleans up callback and user data

### Requirement: Generator generates test stubs
The system SHALL generate test stubs following the async callback pattern from the pilot, including transport creation, client creation, and interface lifecycle tests.

#### Scenario: Test stub generation for interface
- **WHEN** generator processes an interface
- **THEN** system generates test file with main function
- **AND** system generates transport and client creation code
- **AND** system generates interface creation and destruction tests
- **AND** system generates async callback pattern for method tests

#### Scenario: Version info test generation
- **WHEN** generator processes an interface
- **THEN** system generates test for version info retrieval
- **AND** system verifies API version is correct

### Requirement: Generator handles 15 core interfaces
The system SHALL generate implementations for Device, Actions, AppSession, Audio, AudioOutput, Display, Lifecycle2, Localization, Metrics, Network, Presentation, SpeechSynthesis, Stats, TextToSpeech, VideoOutput, and Window interfaces.

#### Scenario: All 15 interfaces processed
- **WHEN** generator runs with all core interfaces
- **THEN** system generates C++ wrapper implementation for each interface
- **AND** system generates test stub for each interface
- **AND** system replaces TODO placeholders with actual implementations

### Requirement: Generator preserves manual implementations
The system SHALL preserve existing manual implementations and only generate code for TODO placeholders, allowing manual patches for complex cases like event subscriptions.

#### Scenario: Manual implementation preservation
- **WHEN** generator encounters a non-TODO implementation
- **THEN** system skips generating code for that function
- **AND** system preserves the manual implementation

#### Scenario: Complex case patch support
- **WHEN** generator produces code for complex patterns
- **THEN** system marks complex sections for manual review
- **AND** system allows manual patches after generation
