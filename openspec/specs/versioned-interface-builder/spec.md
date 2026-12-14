# Versioned Interface Builder Specification

## Purpose

Provides a builder pattern for creating versioned interface instances, enabling consumers to select specific interface versions for ABI stability.

## Requirements

### Requirement: Builder creates versioned interface instances
The system SHALL provide a builder class for each module with static factory methods for each interface version (e.g., `DeviceBuilder::CreateV1(client)`).

#### Scenario: Create V1 interface instance
- **WHEN** a consumer calls `DeviceBuilder::CreateV1(client)`
- **THEN** the system returns an `IDeviceV1&` reference

#### Scenario: Create V2 interface instance
- **WHEN** a consumer calls `DeviceBuilder::CreateV2(client)`
- **THEN** the system returns an `IDeviceV2&` reference

### Requirement: Builder methods accept FireboltClient reference
The system SHALL require builder factory methods to accept a `FireboltClient&` reference parameter.

#### Scenario: Builder with client reference
- **WHEN** a builder factory method is invoked
- **THEN** it accepts `core::FireboltClient& client` as a parameter

### Requirement: Builder uses client interface registry
The system SHALL use the client's `GetInterface<T>()` method to retrieve and cache interface instances.

#### Scenario: Interface caching
- **WHEN** `DeviceBuilder::CreateV1(client)` is called multiple times with the same client
- **THEN** the same interface instance is returned (cached by client)

### Requirement: Versioned interfaces inherit from previous versions
The system SHALL generate interface inheritance chains where each version extends the previous version (e.g., `IDeviceV2` extends `IDeviceV1`).

#### Scenario: Interface inheritance
- **WHEN** V2 interface is generated
- **THEN** it inherits from V1 interface
- **AND** includes all V1 methods plus V2 additions

### Requirement: Breaking changes use new method names
The system SHALL generate new method names with version suffix when a method signature changes between versions (e.g., `GetHdr()` in V1, `GetHdrV2()` in V2).

#### Scenario: Method versioning
- **WHEN** a method's return type changes between V1 and V2
- **THEN** V2 interface has a new method `GetHdrV2()` with the new signature
- **AND** V2 interface still inherits the original `GetHdr()` from V1
