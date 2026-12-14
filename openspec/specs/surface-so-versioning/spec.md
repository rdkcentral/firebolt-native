# Surface SO Versioning Specification

## Purpose

Manages per-surface SO versioning with auto-increment on regeneration, enabling binary compatibility tracking across core and extension surfaces.

## Requirements

### Requirement: SO_VERSION file per surface
The system SHALL maintain an SO_VERSION file in each surface directory (e.g., `src/core/SO_VERSION`, `src/extension/larboard/SO_VERSION`) containing a single integer version number.

#### Scenario: Core SO_VERSION file exists
- **WHEN** the core surface is initialized
- **THEN** `src/core/SO_VERSION` file exists with version number

#### Scenario: Extension SO_VERSION file exists
- **WHEN** an extension surface (larboard, nrdp) is initialized
- **THEN** its SO_VERSION file exists with version number

### Requirement: Generator reads SO_VERSION from surface directory
The system SHALL read the SO_VERSION file from the parent surface directory when generating CMakeLists.txt for a module.

#### Scenario: Read core SO_VERSION
- **WHEN** generating core module CMakeLists.txt
- **THEN** generator reads version from `src/core/SO_VERSION`

#### Scenario: Read extension SO_VERSION
- **WHEN** generating extension module CMakeLists.txt
- **THEN** generator reads version from extension's SO_VERSION file

### Requirement: Generator increments SO_VERSION on regeneration
The system SHALL automatically increment the SO_VERSION file when the generator is invoked with the `--increment-so-version` flag.

#### Scenario: Increment SO version
- **WHEN** generator runs with `--increment-so-version` flag
- **THEN** SO_VERSION file value is incremented by 1

#### Scenario: Create SO_VERSION if missing
- **WHEN** generator runs with `--increment-so-version` flag and SO_VERSION file does not exist
- **THEN** SO_VERSION file is created with value "1"

### Requirement: CMakeLists.txt uses SO_VERSION for library properties
The system SHALL set library VERSION and SOVERSION properties using the value read from the SO_VERSION file.

#### Scenario: Set library version properties
- **WHEN** CMakeLists.txt is generated
- **THEN** it sets `VERSION` to `<SO_VERSION>.0.0`
- **AND** sets `SOVERSION` to the SO_VERSION value

### Requirement: Per-surface generator invocation
The system SHALL accept a `--surface` flag to specify which surface to generate (core, extension) and an `--extension` flag to specify which extension module.

#### Scenario: Generate core surface
- **WHEN** generator is invoked with `--surface core`
- **THEN** it processes all core modules
- **AND** increments `src/core/SO_VERSION`

#### Scenario: Generate specific extension
- **WHEN** generator is invoked with `--surface extension --extension larboard`
- **THEN** it processes only the larboard module
- **AND** increments `src/extension/larboard/SO_VERSION`
