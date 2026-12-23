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
The system SHALL update the SO_VERSION file in the module's surface directory when the module's artifacts are regenerated and its public surface changed, following the ABI change classification rules in `_meta/common`. Regeneration that does not change the public surface SHALL leave SO_VERSION unchanged.

#### Scenario: Increment SO version
- **WHEN** a module is regenerated with public-header changes affecting ABI
- **THEN** the SO_VERSION file value is incremented by 1

#### Scenario: Create SO_VERSION if missing
- **WHEN** a module is regenerated and its surface directory has no SO_VERSION file
- **THEN** SO_VERSION file is created with value "1"

### Requirement: CMakeLists.txt uses SO_VERSION for library properties
The system SHALL set library VERSION and SOVERSION properties using the value read from the SO_VERSION file.

#### Scenario: Set library version properties
- **WHEN** CMakeLists.txt is generated
- **THEN** it sets `VERSION` to `<SO_VERSION>.0.0`
- **AND** sets `SOVERSION` to the SO_VERSION value

### Requirement: Per-surface generator invocation
The system SHALL support regenerating artifacts scoped to a single module, with the surface determined by the module's spec location (`api/core/<module>` for the core surface, `api/extension/<module>` for an extension surface).

#### Scenario: Generate core surface
- **WHEN** a core module's artifacts are regenerated
- **THEN** only that module's outputs are produced
- **AND** `src/core/SO_VERSION` is the version source for the core library

#### Scenario: Generate specific extension
- **WHEN** an extension module's artifacts are regenerated (e.g., larboard)
- **THEN** only that module's outputs are produced
- **AND** `src/extension/<module>/SO_VERSION` is the version source for that extension library
