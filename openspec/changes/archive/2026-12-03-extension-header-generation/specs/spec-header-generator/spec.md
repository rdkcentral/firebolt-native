# Spec Delta

## MODIFIED Requirements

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

### Requirement: Generator generates C++ headers following existing pattern
The system SHALL generate C++ headers following the pattern established by Lifecycle.h, including model types, interface class, implementation class, and interface getter function, with namespace structure firebolt::core::<Module> for core modules or firebolt::extension::<Module> for extension modules when --extension flag is set.

#### Scenario: Generate model types
- **WHEN** the generator processes type definitions
- **THEN** it generates CRTP-based model structs inheriting from FireboltModel with write and read methods

#### Scenario: Generate interface class
- **WHEN** the generator processes API definitions
- **THEN** it generates an interface class with virtual methods for properties, actions, and events

#### Scenario: Generate implementation class
- **WHEN** the generator processes API definitions
- **THEN** it generates an implementation class that accepts FireboltClient& and calls Send or Subscribe

#### Scenario: Generate interface getter
- **WHEN** the generator completes a module
- **THEN** it generates an inline function that returns the interface from client.GetInterface<Module>()

#### Scenario: Use correct namespace structure for core modules
- **WHEN** the generator generates a core module header
- **THEN** it uses namespace firebolt::core::<module> where <module> is the lowercase module name

#### Scenario: Use correct namespace structure for extension modules
- **WHEN** the generator generates an extension module header with --extension flag
- **THEN** it uses namespace firebolt::extension::<module> where <module> is the lowercase module name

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

## ADDED Requirements

### Requirement: Generator supports extension header generation
The system SHALL accept an --extension flag that changes the input spec directory to openspec/specs/api/extension/, output header directory to include/firebolt/extension/<Module>/, test filename pattern to test_extension_<module>.cpp, and namespace to firebolt::extension::<module_lower>.

#### Scenario: Generate extension header with --extension flag
- **WHEN** the generator is invoked with --extension flag
- **THEN** it reads specs from openspec/specs/api/extension/ and outputs headers to include/firebolt/extension/<Module>/<module>.h

#### Scenario: Generate extension test with --extension flag
- **WHEN** the generator is invoked with --extension flag
- **THEN** it generates tests with filename test_extension_<module>.cpp

#### Scenario: Use extension namespace with --extension flag
- **WHEN** the generator is invoked with --extension flag
- **THEN** generated headers use namespace firebolt::extension::<module_lower>
