# _meta/common Specification

## Purpose

Defines implementation standards shared by all Firebolt client surface libraries (core, crypto, and future extension libraries), ensuring consistent ABI stability, header hygiene, transport injection, and testability regardless of wire protocol. Normative detail for ABI governance lives in the companion rulebooks `ABI.md` (cross-language) and `C++ABI.md` (C++-specific), with stable rule identifiers cited by requirements and checklists.

## Requirements

### Requirement: Pimpl Pattern for ABI Stability
All public client classes across every surface SHALL use the Pimpl (Pointer to Implementation) pattern. Public headers SHALL declare only `struct Impl;` and `std::unique_ptr<Impl>` (or equivalent opaque indirection) and SHALL NOT expose implementation members, private headers, or dependencies that could break ABI compatibility across releases.

#### Scenario: Public header contains no implementation details
- **WHEN** a developer examines any public surface header
- **THEN** the header contains only declarations, forward declarations, and standard library types
- **AND** no implementation-specific members or private headers are exposed

#### Scenario: Implementation changes do not break consumers
- **WHEN** an implementation class gains members or changes internals
- **THEN** consumer code compiled against the public header continues to link and run without recompilation

### Requirement: Public Header Hygiene
Public headers SHALL NOT include standard library container types with unstable ABI (e.g., `std::unordered_map`, `std::mutex`, `std::type_index`) or third-party library headers (e.g., `nlohmann/json.hpp`). Such types SHALL appear only in `.cpp` implementation files.

#### Scenario: No STL containers in public headers
- **WHEN** public headers are inspected
- **THEN** STL containers and third-party headers are absent
- **AND** those types are used only inside implementation files

### Requirement: Transport Injection at Construction
Client classes SHALL accept their transport via constructor injection of a transport interface. Clients SHALL NOT construct, locate, or configure transports internally; connection configuration is the transport's responsibility.

#### Scenario: Client constructed with injected transport
- **WHEN** a client object is created
- **THEN** the caller supplies an initialized transport implementation
- **AND** the client contains no transport construction or discovery logic

### Requirement: No Templates at the Library Boundary
Public APIs SHALL use concrete typed classes instead of template instantiations for operations, results, and callbacks, so that all boundary types have stable ABI.

#### Scenario: Typed classes instead of templates
- **WHEN** an API returns an async result or subscribes to an event
- **THEN** the return type is a named concrete class
- **AND** no template parameters appear in public method signatures

### Requirement: Operation Result Pattern
Every request-style API SHALL return an operation object that supports asynchronous consumption via a typed completion callback and synchronous consumption via a blocking wait with timeout, with errors delivered through a dedicated error channel rather than exceptions across the boundary.

#### Scenario: Async consumption
- **WHEN** a caller registers a completion callback on an operation
- **THEN** the callback receives the typed result or error when the operation completes
- **AND** the callback executes on an implementation-defined thread

#### Scenario: Sync consumption with timeout
- **WHEN** a caller blocks on an operation with a timeout
- **THEN** the call returns the typed result on success
- **AND** returns or reports an error on failure or timeout

### Requirement: Subscription Lifetime Pattern
Every event-style API SHALL return a subscription object that remains active until explicitly unsubscribed or destroyed, and SHALL handle platform-initiated cancellation.

#### Scenario: Explicit unsubscribe
- **WHEN** a caller unsubscribes a subscription object
- **THEN** no further events are delivered to its listener

#### Scenario: Cleanup on destruction
- **WHEN** a subscription object is destroyed without explicit unsubscribe
- **THEN** resources are released and no further events are delivered

### Requirement: Testing Baseline
Every surface SHALL provide unit tests for its public classes using a mock transport, covering success, error, timeout, and subscription-cancellation paths.

#### Scenario: Mock transport drives unit tests
- **WHEN** a surface's unit tests run
- **THEN** they exercise public APIs through a mock transport without a live gateway
- **AND** async, sync, error, and unsubscribe paths are covered

### Requirement: File and License Conventions
All source and header files SHALL carry the project license header and follow the project's established naming, formatting, and directory conventions.

#### Scenario: New files carry license header
- **WHEN** a file is added to any surface
- **THEN** it includes the standard copyright and Apache-2.0 license header used by neighboring files

### Requirement: ABI Change Classification
Every change to a published interface SHALL be classified before review as additive, new-revision, visible-behavior, or breaking, per the classification table in `_meta/common/ABI.md`. A reviewer SHALL reject a change misclassified as additive.

#### Scenario: Change classified before review
- **WHEN** a proposal modifies a published header or wire definition
- **THEN** its classification is stated and the required action for that class is followed
- **AND** review comments cite the violated rule identifier (e.g., ABI-8, ABI-CPP1)

### Requirement: Deprecation and Removal Policy
A deprecated public item SHALL keep working for a declared compatibility window. The window length and per-surface mechanism are project decisions recorded in the project's ABI policy file; this spec fixes only the principle that removal requires prior deprecation.

#### Scenario: Deprecated item survives the window
- **WHEN** an item is marked deprecated
- **THEN** it continues to function in every release inside the declared window
- **AND** headers and release notes mark it deprecated

### Requirement: Public Interface Documentation Rules
Every new public type SHALL carry a doxygen `@brief` and `@since` tag; every new function SHALL carry `@brief`, `@param` per parameter, and `@retval`/`@return` for its result. A missing tag is a review error.

#### Scenario: New interface is documented
- **WHEN** a public class, struct, or enum is added
- **THEN** it has `@brief` and `@since` identifying the release that introduced it
- **AND** its functions carry the required parameter and return documentation

### Requirement: ABI Verification Gates
Before release, a change to a published interface SHALL pass these checks: layout comparison (`abidiff` or equivalent) against the last release, an old-caller build against new headers, and an old-caller run against the new implementation. Incompatible results on published interfaces MUST be treated as defects requiring explanation or waiver.

#### Scenario: Old caller still works
- **WHEN** an interface change is prepared for release
- **THEN** the previous release's callers build unchanged against the new headers and run against the new library
- **AND** any `abidiff` incompatibility is explained or waived with reason

### Requirement: Project ABI Policy File
Each surface or project SHALL maintain an ABI policy file (e.g., `LOCAL_ABI.md`) recording its open choices: compatibility window, caller build rules, interface inventory and kinds, tool settings, and waivers. Project rules MAY be stricter than `_meta/common/ABI.md` but MUST NOT be weaker.

#### Scenario: Project records its ABI choices
- **WHEN** a surface adopts these standards
- **THEN** its ABI policy file documents the window, build conditions, and interface inventory
- **AND** no project rule relaxes a `_meta/common` requirement

### Requirement: Client Lifecycle Hardening Standard

Every client surface SHALL adopt the hardened lifecycle pattern proven in the
crypto client: operations started after client destruction SHALL fail
immediately rather than enqueue; pending operations SHALL be failed on
disconnection and on client destruction; user callbacks SHALL run on a
dedicated dispatcher thread off the transport path with exceptions contained;
transport sends SHALL be serialized through a single sender; and client
move/destruction SHALL be memory-safe.

#### Scenario: Operation after client death fails fast
- **WHEN** an operation is requested after the owning client is destroyed
- **THEN** the operation completes with an error instead of hanging or touching freed state

#### Scenario: Pending operations fail on teardown
- **WHEN** the client is destroyed or disconnected with operations in flight
- **THEN** every pending operation completes with an error

#### Scenario: Blocking callback cannot stall the client
- **WHEN** a user callback blocks
- **THEN** transport sends and response processing for other operations continue
