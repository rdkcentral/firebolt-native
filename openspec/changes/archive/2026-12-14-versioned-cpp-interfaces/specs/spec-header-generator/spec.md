# Spec Delta

## MODIFIED Requirements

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

## ADDED Requirements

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

## REMOVED Requirements

### Requirement: Generator generates implementation class
**Reason**: Implementation classes are now generated in separate .cpp files rather than inline in headers.

**Migration**: Use the new DeviceImplV1, DeviceImplV2 classes generated in .cpp files with builder pattern for instantiation.

### Requirement: Generate interface getter
**Reason**: Replaced by builder pattern with static factory methods.

**Migration**: Use DeviceBuilder::CreateV1(client) instead of DeviceInterface(client).
