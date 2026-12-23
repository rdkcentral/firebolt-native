# Spec Delta

## MODIFIED Requirements

### Requirement: Generator increments SO_VERSION on regeneration
The system SHALL update the SO_VERSION file in the module's surface directory when the module's artifacts are regenerated and its public surface changed, following the ABI change classification rules in `_meta/common`. Regeneration that does not change the public surface SHALL leave SO_VERSION unchanged.

#### Scenario: Increment SO version
- **WHEN** a module is regenerated with public-header changes affecting ABI
- **THEN** the SO_VERSION file value is incremented by 1

#### Scenario: Create SO_VERSION if missing
- **WHEN** a module is regenerated and its surface directory has no SO_VERSION file
- **THEN** SO_VERSION file is created with value "1"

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
