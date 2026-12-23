# Spec Header Generator Specification

## Purpose

Automates generation of C++ API headers from OpenSpec YAML specifications, ensuring consistency between spec definitions and native implementation while reducing manual maintenance effort.

## Requirements

### Requirement: Generation is meta-spec driven
The system SHALL generate C++ client artifacts (headers, implementations, tests) from API spec frontmatter guided by `_meta/common` and `_meta/<surface>` implementation standards plus exemplar modules, rather than from hardcoded template logic. The generation agent SHALL read the surface's meta-specs and at least one known-good exemplar module before producing output.

#### Scenario: Agent reads standards before generating
- **WHEN** a module's artifacts are generated
- **THEN** the generator consumes the module's `spec.md` frontmatter, `_meta/common` standards, the surface's `_meta/<surface>` standards, and an exemplar module
- **AND** output conforms to the patterns those documents define (Pimpl, operation types, subscription wrappers)

#### Scenario: New API shape requires no generator code change
- **WHEN** an API shape not previously handled arises (e.g., shared-buffer operations, typed error enums)
- **THEN** generation proceeds by applying the relevant `_meta` surface standards
- **AND** no imperative generator/template code must be added

### Requirement: Generated output is deterministically verified
The system SHALL verify generated artifacts through deterministic checks: a spec-coverage check that every action, property, event, and type in the spec frontmatter appears in the output, a build check, and an ABI/SO_VERSION check. Generated code SHALL remain committed source; generation is an authoring step, not a build step.

#### Scenario: Coverage check catches dropped surface
- **WHEN** generated output omits a spec-declared method, type, or event
- **THEN** the coverage verifier reports the missing element and generation is not accepted

#### Scenario: Build and ABI gates
- **WHEN** generated artifacts are produced
- **THEN** the project builds successfully and public-header ABI expectations (Pimpl structure, no forbidden includes) hold
- **AND** results are reviewed as a normal code change

### Requirement: Unit tests are generated per module
The system SHALL generate unit tests for each module covering its public API surface (operation sync/async paths, subscription lifecycle, error paths) in addition to integration tests, following the testing baseline in `_meta/common`.

#### Scenario: Unit tests accompany generated module
- **WHEN** a module's artifacts are generated
- **THEN** unit tests exercising the module's operations and subscriptions with a mock transport are produced alongside integration tests
