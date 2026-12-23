# Spec Delta

## MODIFIED Requirements

### Requirement: Module and Interface Structure
Native surface modules SHALL be organized as `firebolt::<surface>::<module>` namespaces, where `<surface>` is `core` or `extension` and `<module>` is the lowercase module name (e.g., `firebolt::core::device`, `firebolt::extension::nrdp`). Each module SHALL expose an interface class (`I<Module>`), an implementation class (`<Module>`) constructed with a `FireboltClient&`, and a handle accessor (`Get<Module>Handle`) that resolves the per-client instance through the client's interface registry rather than a module-owned static cache. Core module headers SHALL reside at `include/firebolt/core/<Module>.h`; extension module headers SHALL reside at `include/firebolt/extension/<module>/<Module>.h`.

#### Scenario: Module exposes interface and implementation
- **WHEN** a consumer includes a native surface module header
- **THEN** it finds an `I<Module>` interface, a `<Module>` class implementing it, and a `Get<Module>Handle(client)` accessor
- **AND** the implementation uses Pimpl per `_meta/common`

#### Scenario: Extension module namespace and layout
- **WHEN** a consumer includes an extension module header
- **THEN** the module's types live under `firebolt::extension::<module>`
- **AND** the primary header is `include/firebolt/extension/<module>/<Module>.h`

#### Scenario: Handle accessor uses client registry
- **WHEN** `Get<Module>Handle(client)` is invoked
- **THEN** the per-client instance is obtained from the `FireboltClient` interface registry
- **AND** no module-owned static instance map is maintained

### Requirement: Spec-Frontmatter Generation Format
Each native surface module SHALL be specified by `openspec/specs/api/<surface>/<module>/spec.md` (for example `api/core/device/spec.md` or `api/extension/nrdp/spec.md`) whose YAML frontmatter declares module metadata, types, properties, actions, events, and platform filtering in the format consumed by code generation. The frontmatter is the authoritative input for generated artifacts.

#### Scenario: Frontmatter declares full module surface
- **WHEN** a module spec is authored
- **THEN** its frontmatter contains `module`, `version`, `platform`, `types`, and the `properties`/`actions`/`events` sections used by generation
- **AND** every generated public method traces to a frontmatter entry

#### Scenario: Extension module spec location
- **WHEN** an extension module spec is authored
- **THEN** it resides at `openspec/specs/api/extension/<module>/spec.md`
- **AND** its frontmatter follows the same format as core module specs

### Requirement: Normative Generation Mapping
The mapping from spec frontmatter fields to C++ constructs SHALL follow `openspec/specs/_meta/core/generation.md`, which is the authoritative field-by-field translation for generated and hand-written native surface code (core and extension). Generated artifacts SHALL NOT replicate legacy `FireboltModel`/`FireboltOperation<T>`/`*Request`-model shapes documented as divergent in that file.

#### Scenario: Generated method matches mapping rules
- **WHEN** code is generated or reviewed against a module spec
- **THEN** type mappings, naming rules, version suffixes, platform filtering, and operation/subscription selection follow `generation.md`
- **AND** any deviation from the legacy Python generator's output shape is intentional per the divergence table

#### Scenario: Extension module follows same mapping
- **WHEN** an extension module's artifacts are generated or reviewed
- **THEN** the same `generation.md` field mappings apply, with the surface determining namespace and output paths
