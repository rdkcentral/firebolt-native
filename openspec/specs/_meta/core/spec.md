# _meta/core Specification

## Purpose

Defines implementation standards for the Firebolt core client surface: module and interface structure, operation and subscription types, JSON-RPC wire conventions, and the spec format that drives code generation.

## Requirements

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

### Requirement: Common Operation Types in the Common Runtime
Frequently used return types SHALL use shared operation types provided by the common runtime (the `firebolt-common` static archive embedded in `libfirebolt-core.so`; e.g., `BoolOperation`, `StringOperation`, `IntOperation`, `DoubleOperation`, `UInt64Operation`) rather than per-module duplicates.

#### Scenario: Bool-returning method uses BoolOperation
- **WHEN** a module method returns a boolean
- **THEN** its signature returns `BoolOperation` from `firebolt::common`
- **AND** consumers call `Get()`/`Then()` for sync/async consumption

### Requirement: Custom Operation Types for Module-Specific Returns
Module-specific struct return types SHALL have dedicated operation types (e.g., `ClosedCaptionsSettingsOperation`) declared in the same module header as their struct, implemented with Pimpl in the module's `.cpp`, and parsing JSON-RPC string responses into typed values.

#### Scenario: Custom operation parses JSON-RPC response
- **WHEN** a custom operation completes
- **THEN** its implementation checks the response for a JSON-RPC `error` field
- **AND** on success parses the JSON payload into the module's struct type
- **AND** JSON parsing never appears in public headers

### Requirement: Typed Subscription Wrappers for Complex Events
Events whose payloads are structs SHALL use typed subscription wrappers declared in the module header (e.g., `VideoResolutionSubscription`, `ClosedCaptionsSettingsSubscription`) that wrap `FireboltSubscription` and expose typed `OnEvent` callbacks; events with primitive payloads SHALL use the common subscription types (`BoolSubscription`, `StringSubscription`, `UInt64Subscription`, `StringArraySubscription`).

#### Scenario: Struct-payload event uses typed wrapper
- **WHEN** an event delivers a module struct payload
- **THEN** the module's `On<Event>` method returns the corresponding typed subscription wrapper
- **AND** the wrapper's `OnEvent` callback receives the parsed struct type

### Requirement: JSON-RPC Wire Conventions
Method names SHALL follow `<module>.<action>` camelCase (e.g., `accessibility.closedCaptionsSettings`); event names SHALL follow `<module>.on<Event>` (e.g., `device.onHdrChanged`). Module method and event names SHALL match the names declared in the module's spec frontmatter.

#### Scenario: Method name matches spec
- **WHEN** generated or handwritten module code issues a request
- **THEN** the JSON-RPC method string equals the spec-declared action name
- **AND** subscription event strings equal the spec-declared event names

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
