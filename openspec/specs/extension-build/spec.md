# extension-build Specification

## Purpose

Defines how Firebolt extension modules are packaged as independently built and installed shared libraries that consume the unified `FireboltClient`, alongside the core client library.

## Requirements

### Requirement: Each extension builds as an independent shared library
The system SHALL compile each enabled extension module into its own shared library target named `firebolt-<module>` using the lowercase module name (e.g., `firebolt-nrdp`, `firebolt-larboard`), and SHALL NOT produce a combined multi-module extension library.

#### Scenario: Single extension enabled
- **WHEN** the build is configured with only `FIREBOLT_BUILD_NRDP=ON`
- **THEN** the build produces `libfirebolt-nrdp`
- **AND** no Larboard library is produced

#### Scenario: Both extensions enabled
- **WHEN** the build is configured with both extension options enabled
- **THEN** the build produces `libfirebolt-nrdp` and `libfirebolt-larboard` as separate targets

### Requirement: Extension builds are independently opt-in
The system SHALL provide a `FIREBOLT_BUILD_<MODULE>` CMake option per extension module (e.g., `FIREBOLT_BUILD_NRDP`, `FIREBOLT_BUILD_LARBOARD`), each defaulting to OFF, such that enabling one extension does not cause the other to build.

#### Scenario: Options default off
- **WHEN** the project is configured without extension options
- **THEN** no extension library targets are created

#### Scenario: Enabling one extension
- **WHEN** `FIREBOLT_BUILD_LARBOARD=ON` and `FIREBOLT_BUILD_NRDP` is unset
- **THEN** only the Larboard extension target is added to the build

### Requirement: Extension modules follow per-module directory layout
Each extension module SHALL place its implementation sources, CMakeLists.txt, and SO_VERSION file under `src/extension/<module>/` (lowercase module name), and SHALL place its public headers under `include/firebolt/extension/<module>/` with a capitalized `<Module>.h` primary header, allowing additional sibling headers per module.

#### Scenario: NRDP layout
- **WHEN** the NRDP extension is built
- **THEN** its sources and SO_VERSION reside in `src/extension/nrdp/`
- **AND** its public header is `include/firebolt/extension/nrdp/NRDP.h`

#### Scenario: Room for sibling headers
- **WHEN** an extension module gains additional public headers
- **THEN** they reside alongside the primary header in `include/firebolt/extension/<module>/` without restructuring

### Requirement: Extension libraries use per-module SO versioning
Each extension module SHALL maintain an SO_VERSION file in its own `src/extension/<module>/` directory, and its shared library SHALL set `VERSION` to `<SO_VERSION>.0.0` and `SOVERSION` to the `<SO_VERSION>` value.

#### Scenario: Library version properties
- **WHEN** an extension library target is created
- **THEN** its VERSION and SOVERSION properties derive from `src/extension/<module>/SO_VERSION`

### Requirement: Extension libraries link the unified core client
Each extension library SHALL PUBLIC-link `firebolt-core` so module code can issue requests and subscriptions through `FireboltClient` and use common operation/subscription types (whose symbols resolve from `libfirebolt-core.so`). Extensions SHALL NOT link `firebolt-common` directly — it is a static build-time archive folded into `libfirebolt-core`, and linking it would embed a second copy of common objects in the extension.

#### Scenario: Extension consumes FireboltClient
- **WHEN** an extension module method issues a request
- **THEN** it calls `Send`/`Subscribe` on the `core::FireboltClient&` it was constructed with
- **AND** the extension library resolves those symbols from `firebolt-core`

### Requirement: Extension artifacts install independently
For each extension module, a `FIREBOLT_INSTALL_<MODULE>` CMake option SHALL install the module's public headers, and when the module is also built, its shared library SHALL be installed to the Firebolt library destination.

#### Scenario: Install headers only
- **WHEN** `FIREBOLT_INSTALL_NRDP=ON` and the NRDP library is not built
- **THEN** the NRDP public headers are installed and no NRDP library is installed

#### Scenario: Install built library
- **WHEN** `FIREBOLT_BUILD_LARBOARD=ON` and `FIREBOLT_INSTALL_LARBOARD=ON`
- **THEN** the Larboard headers and `libfirebolt-larboard` are installed
