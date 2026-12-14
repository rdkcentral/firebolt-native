# Spec Header Generator Specification

## Purpose

Automates generation of C++ API headers from OpenSpec YAML specifications, ensuring consistency between spec definitions and native implementation while reducing manual maintenance effort.

## Requirements

### Requirement: Specs are copied from firebolt-js-client to local structure
The system SHALL copy API module specs from firebolt-js-client openspec/specs/api to local openspec/specs/api/core/<module>/spec.md structure, using the current snapshot as the starting point.

#### Scenario: Copy all 13 module specs
- **WHEN** the initial setup is performed
- **THEN** all 13 module specs are copied to openspec/specs/api/core/<module>/spec.md

#### Scenario: Preserve spec format
- **WHEN** specs are copied
- **THEN** the YAML frontmatter and content remain unchanged

#### Scenario: Support future secure path organization
- **WHEN** the local spec structure is created
- **THEN** it allows future addition of api/secure/<surface>/<module>/spec.md paths

### Requirement: Generator parses YAML spec frontmatter
The system SHALL parse YAML frontmatter from spec.md files in the local openspec/specs/api/core directory (or openspec/specs/api/extension directory when --extension flag is set), extracting module metadata, type definitions, properties, actions, and events.

#### Scenario: Parse module metadata
- **WHEN** the generator reads a spec.md file
- **THEN** it extracts module name, version, platform, stability, and description from the YAML frontmatter

#### Scenario: Parse type definitions
- **WHEN** the generator encounters a types section
- **THEN** it extracts all enum and object type definitions with their properties and values

#### Scenario: Parse API definitions
- **WHEN** the generator encounters properties, actions, or events sections
- **THEN** it extracts all API definitions with their parameters, results, and platform overrides

### Requirement: Generator filters by platform
The system SHALL filter modules and APIs based on platform classification, processing only modules with platform "native" or "both", and skipping web-only modules and web-only APIs within both-platform modules.

#### Scenario: Skip web-only module
- **WHEN** a module has platform "web"
- **THEN** the generator skips generating headers for that module

#### Scenario: Process native-only module
- **WHEN** a module has platform "native"
- **THEN** the generator generates headers for that module

#### Scenario: Process both-platform module
- **WHEN** a module has platform "both"
- **THEN** the generator generates headers for that module

#### Scenario: Skip web-only API in both-platform module
- **WHEN** an API within a both-platform module has platform "web"
- **THEN** the generator skips that specific API

#### Scenario: Process native API in both-platform module
- **WHEN** an API within a both-platform module has platform "native" or no platform override
- **THEN** the generator generates that API

### Requirement: Generator maps spec types to C++ types
The system SHALL map spec primitive types and type references to appropriate C++ types, including bool, string, unsigned, double, array, enum, and object types.

#### Scenario: Map primitive types
- **WHEN** the generator encounters a primitive type
- **THEN** it maps bool to bool, string to std::string, unsigned to uint64_t, and double to double

#### Scenario: Map array types
- **WHEN** the generator encounters an array type
- **THEN** it maps it to std::vector<T> where T is the item type

#### Scenario: Map enum types
- **WHEN** the generator encounters an enum type reference
- **THEN** it maps it to an enum class with safe identifiers

#### Scenario: Map object types
- **WHEN** the generator encounters an object type reference
- **THEN** it maps it to a struct with the appropriate fields

#### Scenario: Map date-time format
- **WHEN** the generator encounters a string with format date-time
- **THEN** it maps it to std::string with ISO 8601 format documentation

### Requirement: Generator handles enum serialization with safe identifiers
The system SHALL generate enum classes with safe identifiers derived from wire values, and include inline toString and fromString logic in model write and read methods for serialization.

#### Scenario: Generate safe enum identifiers
- **WHEN** an enum value has a wire value containing non-identifier characters
- **THEN** the generator creates a safe C++ identifier (e.g., "app:adult" becomes AppAdult, "hdcp2.2" becomes Hdcp2_2)

#### Scenario: Serialize enum to string
- **WHEN** a model writes an enum field to FireboltObject
- **THEN** the write method converts the enum value to its wire string representation

#### Scenario: Deserialize string to enum
- **WHEN** a model reads an enum field from FireboltObject
- **THEN** the read method converts the wire string to the appropriate enum value

### Requirement: Generator emits constraint comments
The system SHALL emit inline comments documenting numeric and string constraints on fields and method signatures, using the format "Constraints: minimum=X, maximum=Y" or "Constraints: minLength=A, maxLength=B, pattern=C".

#### Scenario: Emit numeric constraint comment
- **WHEN** a field has minimum or maximum constraints
- **THEN** the generator emits a comment with the constraint values

#### Scenario: Emit string constraint comment
- **WHEN** a field has minLength, maxLength, or pattern constraints
- **THEN** the generator emits a comment with the constraint values

#### Scenario: No constraint comment when unconstrained
- **WHEN** a field has no constraints
- **THEN** the generator does not emit a constraint comment

### Requirement: Generator handles optional parameters
The system SHALL map optional parameters (required: false) to std::optional<T> with default value std::nullopt in method signatures.

#### Scenario: Generate optional parameter
- **WHEN** a parameter has required: false
- **THEN** the method signature uses std::optional<T> with default std::nullopt

#### Scenario: Generate required parameter
- **WHEN** a parameter has required: true
- **THEN** the method signature uses a plain reference or value type without optional wrapper

### Requirement: Generator generates C++ headers following existing pattern
The system SHALL generate C++ headers with versioned interfaces (e.g., IDeviceV1, IDeviceV2), builder classes (e.g., DeviceBuilder), and model type declarations, with namespace structure firebolt::core::<Module> for core modules or firebolt::extension::<Module> for extension modules.

#### Scenario: Generate versioned interfaces
- **WHEN** the generator processes API definitions with version tags
- **THEN** it generates interface classes for each version (IDeviceV1, IDeviceV2)
- **AND** each version's interface inherits from the previous version

#### Scenario: Generate builder class
- **WHEN** the generator completes a module
- **THEN** it generates a builder class with static factory methods (CreateV1, CreateV2)

#### Scenario: Generate model type declarations
- **WHEN** the generator processes type definitions
- **THEN** it generates model struct and enum declarations in the header
- **AND** write/read method declarations only (implementations in .cpp)

#### Scenario: Use correct namespace structure for core modules
- **WHEN** the generator generates a core module header
- **THEN** it uses namespace firebolt::core::<module> where <module> is the lowercase module name

#### Scenario: Use correct namespace structure for extension modules
- **WHEN** the generator generates an extension module header
- **THEN** it uses namespace firebolt::extension::<module> where <module> is the lowercase module name

### Requirement: Generator generates integration tests
The system SHALL generate integration test files for each module following the test_core_lifecycle.cpp pattern, including basic instantiation, method call, and event subscription tests.

#### Scenario: Generate basic instantiation test
- **WHEN** the generator creates a test file
- **THEN** it includes a test that instantiates the module with FireboltClient

#### Scenario: Generate method call test
- **WHEN** the generator processes actions or properties
- **THEN** it includes a test that calls a method and verifies the operation is valid

#### Scenario: Generate event subscription test
- **WHEN** the generator processes events
- **THEN** it includes a test that subscribes to an event and verifies the subscription is active

#### Scenario: Generate event callback with cancelled parameter
- **WHEN** the generator generates an event method
- **THEN** the callback signature includes a bool cancelled parameter
- **AND** the signature is std::function<void(const T&, bool cancelled)>

#### Scenario: Generate event injection tests
- **WHEN** the generator creates a test file for a module with events
- **THEN** it includes tests for event injection with result field, params field, and preference for result over params

### Requirement: Generator handles shared module types
The system SHALL generate a Shared.h header containing only the AgePolicy enum from the shared module, skipping ListenResponse and FireboltError as they are internal-only types not exposed to applications.

#### Scenario: Generate shared enum
- **WHEN** the generator processes the shared module
- **THEN** it generates a Shared.h header with the AgePolicy enum

#### Scenario: Skip internal shared types
- **WHEN** the generator encounters ListenResponse or FireboltError in the shared module
- **THEN** it does not generate headers for these types

### Requirement: Generator commits generated files to repository
The system SHALL generate headers and test files that are committed to the repository, with regeneration performed manually when specs change rather than automatically on every build.

#### Scenario: Generate core module to correct output directory
- **WHEN** the generator runs without --extension flag
- **THEN** it writes headers to include/firebolt/core/ and tests to tests/integration/

#### Scenario: Generate extension module to correct output directory
- **WHEN** the generator runs with --extension flag
- **THEN** it writes headers to include/firebolt/extension/<Module>/ and tests to tests/integration/

#### Scenario: Manual regeneration workflow
- **WHEN** specs change in firebolt-js-client
- **THEN** developers manually run the generator script and commit the updated files

### Requirement: Generator supports extension header generation
The system SHALL accept --surface and --extension flags to specify which surface and module to generate, with per-surface SO version auto-increment support.

#### Scenario: Generate core surface with --surface flag
- **WHEN** the generator is invoked with --surface core
- **THEN** it reads specs from openspec/specs/api/core/
- **AND** outputs headers to include/firebolt/core/
- **AND** outputs implementations to src/core/<module>/src/
- **AND** increments src/core/SO_VERSION

#### Scenario: Generate specific extension with --extension flag
- **WHEN** the generator is invoked with --surface extension --extension larboard
- **THEN** it reads specs from openspec/specs/api/extension/Larboard/
- **AND** outputs headers to include/firebolt/extension/Larboard/
- **AND** outputs implementations to src/extension/larboard/src/
- **AND** increments src/extension/larboard/SO_VERSION

#### Scenario: Use extension namespace with --extension flag
- **WHEN** the generator generates an extension module header
- **THEN** generated headers use namespace firebolt::extension::<module_lower>

### Requirement: Generator parses baseline and version tags
The system SHALL parse the baseline field from spec YAML (defaulting to V1 if absent) and version tags on methods, types, and properties to determine which interface version each belongs to.

#### Scenario: Parse baseline field
- **WHEN** the generator reads a spec.md file
- **THEN** it extracts the baseline field (e.g., baseline: V1)
- **AND** defaults to V1 if the field is absent

#### Scenario: Parse method version tags
- **WHEN** the generator encounters a method with a version tag
- **THEN** it assigns that method to the specified interface version

#### Scenario: Parse type version tags
- **WHEN** the generator encounters a type definition with a version tag
- **THEN** it generates a versioned model type (e.g., HdrCapabilitiesV1, HdrCapabilitiesV2)

### Requirement: Generator groups methods by version
The system SHALL group methods cumulatively by version, where each version's interface includes all methods from the baseline and all earlier versions.

#### Scenario: Cumulative method grouping
- **WHEN** a module has baseline V1 and methods tagged with V2
- **THEN** V1 interface includes all V1 methods
- **AND** V2 interface includes all V1 methods plus V2 additions

### Requirement: Generator generates separate .cpp implementation files
The system SHALL generate one .cpp file per interface version containing the implementation class, model serialization, and enum helper implementations.

#### Scenario: Generate V1 implementation
- **WHEN** a module has V1 interface
- **THEN** generator creates src/core/<module>/src/<Module>V1.cpp
- **AND** includes DeviceImplV1 class implementation
- **AND** includes model serialization implementations
- **AND** includes enum helper implementations

#### Scenario: Generate V2 implementation
- **WHEN** a module has V2 interface
- **THEN** generator creates src/core/<module>/src/<Module>V2.cpp
- **AND** DeviceImplV2 inherits from DeviceImplV1
- **AND** includes only V2-specific method implementations

### Requirement: Generator generates CMakeLists.txt per module
The system SHALL generate a CMakeLists.txt file for each module that reads the surface-level SO_VERSION and configures the library with appropriate VERSION and SOVERSION properties.

#### Scenario: Generate module CMakeLists.txt
- **WHEN** the generator processes a module
- **THEN** it creates src/core/<module>/CMakeLists.txt
- **AND** reads SO_VERSION from the surface directory
- **AND** sets library VERSION and SOVERSION properties
- **AND** links to firebolt-core-client and firebolt-common

### Requirement: Generator handles versioned model types
The system SHALL generate versioned model types when a type definition includes a version tag, with inheritance when the type has an extends field.

#### Scenario: Generate versioned struct
- **WHEN** a struct has version V2 tag
- **THEN** generator creates HdrCapabilitiesV2 struct
- **AND** includes all properties listed in the V2 definition

#### Scenario: Generate inherited struct
- **WHEN** a struct has version V2 tag with extends: V1
- **THEN** generator does not use C++ inheritance
- **AND** explicitly lists all properties in the V2 definition

### Requirement: Generator handles versioned enums
The system SHALL generate versioned enum types when an enum definition includes a version tag, with separate toString/fromString helpers per version.

#### Scenario: Generate versioned enum
- **WHEN** an enum has version V2 tag
- **THEN** generator creates DeviceClassV2 enum
- **AND** generates DeviceClassV2ToString and DeviceClassV2FromString helpers

### Requirement: Generator moves model serialization to .cpp
The system SHALL generate model write and read method declarations in headers, but implement them in the .cpp files to enable ABI stability.

#### Scenario: Serialization declarations in header
- **WHEN** a model struct is generated
- **THEN** the header contains void write(FireboltObject& object) const declaration
- **AND** the header contains void read(const FireboltObject& object) declaration

#### Scenario: Serialization implementations in .cpp
- **WHEN** a model struct is generated
- **THEN** the .cpp file contains the write() method implementation
- **AND** the .cpp file contains the read() method implementation

### Requirement: Generator auto-increments SO_VERSION
The system SHALL increment the SO_VERSION file in the surface directory when invoked with the --increment-so-version flag.

#### Scenario: Increment SO version on regeneration
- **WHEN** generator runs with --increment-so-version flag
- **THEN** it reads the current SO_VERSION value
- **AND** increments it by 1
- **AND** writes the new value back to the file

### Requirement: Generator generates all 13 API modules
The system SHALL generate headers and tests for all 13 API modules: Accessibility, Actions, Advertising, Device, Discovery, Display, Lifecycle2, Localization, Metrics, Network, VideoOutput, and Shared.

#### Scenario: Generate all module headers
- **WHEN** the generator runs with the spec directory
- **THEN** it produces 13 header files in include/firebolt/core/

#### Scenario: Generate all module tests
- **WHEN** the generator runs with the spec directory
- **THEN** it produces 13 test files in tests/integration/
