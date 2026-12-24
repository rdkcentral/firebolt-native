# Spec Delta

## REMOVED Requirements

### Requirement: Specs are copied from firebolt-js-client to local structure
**Reason**: Describes the one-time spec-ingestion step of the retired Python header generator workflow; module specs are now authored and maintained directly under `openspec/specs/api/<surface>/<module>/`.
**Migration**: No action; existing spec files remain the authoritative input for the generate-module skill workflow.

### Requirement: Generator parses YAML spec frontmatter
**Reason**: Describes internals of the retired Python header generator (`scripts/generate_headers.py`), which has no remaining consumers once extension modules move to the meta-spec generation pipeline.
**Migration**: The generate-module skill parses spec frontmatter guided by `_meta` standards; `verify_spec_coverage.py` retains the deterministic frontmatter checks.

### Requirement: Generator filters by platform
**Reason**: Describes platform-filtering behavior of the retired Python header generator.
**Migration**: Platform filtering is applied by the generate-module skill per `_meta/core/generation.md` rules.

### Requirement: Generator maps spec types to C++ types
**Reason**: Describes type-mapping logic of the retired Python header generator.
**Migration**: Type mappings are defined normatively in `_meta/core/generation.md` and applied during skill-driven generation.

### Requirement: Generator handles enum serialization with safe identifiers
**Reason**: Describes enum code-generation logic of the retired Python header generator.
**Migration**: Enum serialization follows `_meta/core/generation.md` naming and write/read conventions.

### Requirement: Generator emits constraint comments
**Reason**: Describes constraint-comment emission of the retired Python header generator.
**Migration**: Documentation and constraint conventions are governed by `_meta/common` and `_meta/core` standards.

### Requirement: Generator handles optional parameters
**Reason**: Describes optional-parameter mapping of the retired Python header generator.
**Migration**: Optional parameter mapping follows `_meta/core/generation.md`.

### Requirement: Generator generates C++ headers following existing pattern
**Reason**: Describes header-generation behavior of the retired Python header generator.
**Migration**: Headers are produced by the generate-module skill following `_meta` standards and exemplar modules.

### Requirement: Generator generates integration tests
**Reason**: Describes test-generation behavior of the retired Python header generator.
**Migration**: Unit and integration tests are authored per module per the `_meta/common` testing baseline.

### Requirement: Generator handles shared module types
**Reason**: Describes shared-type handling of the retired Python header generator.
**Migration**: Shared types follow `_meta/core` conventions for cross-module references.

### Requirement: Generator commits generated files to repository
**Reason**: Describes the retired Python generator's commit step; generated code is now ordinary committed source produced by the skill workflow.
**Migration**: Generated artifacts are committed and reviewed as normal code changes.

### Requirement: Generator supports extension header generation
**Reason**: Describes the `--surface extension` path of the retired Python header generator.
**Migration**: Extension modules are generated through the same generate-module skill workflow with the `extension` surface.

### Requirement: Generator parses baseline and version tags
**Reason**: Describes version-tag parsing of the retired Python header generator.
**Migration**: Versioning rules (baseline, `since`, V2 suffixes) are defined in `_meta/core/generation.md`.

### Requirement: Generator groups methods by version
**Reason**: Describes version-grouping logic of the retired Python header generator.
**Migration**: Version grouping follows `_meta/core/generation.md` §3–§4.

### Requirement: Generator generates separate .cpp implementation files
**Reason**: Describes implementation-file generation of the retired Python header generator.
**Migration**: Implementation files are authored per module following Pimpl conventions in `_meta/common`.

### Requirement: Generator generates CMakeLists.txt per module
**Reason**: Describes CMakeLists generation of the retired Python header generator; build files are now maintained directly per surface/module.
**Migration**: `src/core/CMakeLists.txt` and `src/extension/<module>/CMakeLists.txt` are maintained as ordinary build files.

### Requirement: Generator handles versioned model types
**Reason**: Describes versioned-model generation of the retired Python header generator.
**Migration**: Versioned types follow `_meta/core/generation.md`.

### Requirement: Generator handles versioned enums
**Reason**: Describes versioned-enum generation of the retired Python header generator.
**Migration**: Versioned enums follow `_meta/core/generation.md`.

### Requirement: Generator moves model serialization to .cpp
**Reason**: Describes serialization-placement logic of the retired Python header generator.
**Migration**: Serialization lives in module `.cpp` files per Pimpl rules in `_meta/common`.

### Requirement: Generator auto-increments SO_VERSION
**Reason**: Describes the `--increment-so-version` flag of the retired Python header generator.
**Migration**: SO_VERSION is updated deliberately during regeneration per `surface-so-versioning` and `_meta/common` ABI rules.

### Requirement: Generator generates all 13 API modules
**Reason**: Describes bulk-generation behavior of the retired Python header generator for the core surface.
**Migration**: Modules are generated individually via the generate-module skill and verified by `verify_spec_coverage.py`.
