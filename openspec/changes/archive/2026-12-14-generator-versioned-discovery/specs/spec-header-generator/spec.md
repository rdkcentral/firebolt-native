# Spec Delta

## MODIFIED Requirements

### Requirement: Generator parses version tags on actions
The system SHALL parse version tags from action definitions to determine which interface version each action belongs to.

#### Scenario: action with version V2 tag
- **WHEN** an action has a version tag of V2
- **THEN** the action is assigned to interface version V2

#### Scenario: action without version tag
- **WHEN** an action has no version tag
- **THEN** the action is assigned to the baseline version (default V1)

### Requirement: Generator parses version tags on parameters
The system SHALL parse version tags from parameter definitions to determine which interface version each parameter belongs to.

#### Scenario: parameter with version V2 tag
- **WHEN** a parameter has a version tag of V2
- **THEN** the parameter is assigned to interface version V2

### Requirement: Generator detects action version from parameter versions
The system SHALL assign an action to the highest version of its parameters when any parameter has a version tag greater than baseline.

#### Scenario: action with V2 parameter
- **WHEN** an action has a parameter tagged as V2
- **THEN** the action is assigned to version V2

### Requirement: Generator generates versioned model types with C++ inheritance
The system SHALL generate versioned model types where V2 types inherit from V1 types using C++ inheritance.

#### Scenario: WatchedParamsV2 inherits from WatchedParamsV1
- **WHEN** WatchedParamsV2 is generated
- **THEN** it inherits from WatchedParamsV1
- **AND** it includes only the V2-specific fields

#### Scenario: WatchedParamsV2 write calls parent write
- **WHEN** WatchedParamsV2::write is generated
- **THEN** it calls WatchedParamsV1::write first
- **AND** then writes V2-specific fields

#### Scenario: WatchedParamsV2 read calls parent read
- **WHEN** WatchedParamsV2::read is generated
- **THEN** it calls WatchedParamsV1::read first
- **AND** then reads V2-specific fields

### Requirement: Generator generates versioned interfaces with inheritance
The system SHALL generate versioned interface classes where each version inherits from the previous version.

#### Scenario: IDiscoveryV2 inherits from IDiscoveryV1
- **WHEN** IDiscoveryV2 is generated
- **THEN** it inherits from IDiscoveryV1
- **AND** it includes all V1 methods plus V2 additions

### Requirement: Generator generates version suffix for versioned actions
The system SHALL generate method names with version suffix when an action is assigned to a version greater than baseline.

#### Scenario: WatchedV2 method name
- **WHEN** watched action is assigned to version V2
- **THEN** the method name is WatchedV2 in the V2 interface

### Requirement: Generator generates versioned implementations with inheritance
The system SHALL generate versioned implementation classes where each version inherits from the previous version.

#### Scenario: DiscoveryV2 inherits from DiscoveryV1
- **WHEN** DiscoveryV2 is generated
- **THEN** it inherits from DiscoveryV1
- **AND** it implements only V2-specific methods

### Requirement: Generator generates handle functions per version
The system SHALL generate handle functions for each interface version (e.g., GetDiscoveryV1Handle, GetDiscoveryV2Handle).

#### Scenario: GetDiscoveryV1Handle function
- **WHEN** V1 interface is generated
- **THEN** GetDiscoveryV1Handle function is generated

#### Scenario: GetDiscoveryV2Handle function
- **WHEN** V2 interface is generated
- **THEN** GetDiscoveryV2Handle function is generated

### Requirement: Generator generates separate .cpp files per version
The system SHALL generate separate .cpp implementation files for each interface version.

#### Scenario: DiscoveryV1.cpp file
- **WHEN** V1 interface is generated
- **THEN** src/core/DiscoveryV1.cpp is generated with V1 implementations

#### Scenario: DiscoveryV2.cpp file
- **WHEN** V2 interface is generated
- **THEN** src/core/DiscoveryV2.cpp is generated with V2 implementations

### Requirement: Generator generates versioned enums
The system SHALL generate versioned enum types when an enum definition includes a version tag.

#### Scenario: EntityTypeV2 enum
- **WHEN** EntityType enum has version V2 tag
- **THEN** EntityTypeV2 enum is generated
- **AND** EntityTypeV2ToString and EntityTypeV2FromString helpers are generated
