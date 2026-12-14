# Spec Delta

## MODIFIED Requirements

### Requirement: watched action supports entityType parameter
The system SHALL add an optional entityType parameter to the watched action to distinguish between linear channels and VOD programs.

#### Scenario: watched with entityType channel
- **WHEN** an app calls watched with entityType set to "channel"
- **THEN** the platform records the entity as a linear channel

#### Scenario: watched with entityType program
- **WHEN** an app calls watched with entityType set to "program"
- **THEN** the platform records the entity as a VOD program

#### Scenario: watched without entityType defaults to program
- **WHEN** an app calls watched without entityType parameter
- **THEN** the platform treats the entity as a VOD program (default)

### Requirement: EntityType enum defines channel and program values
The system SHALL provide an EntityType enum with values "channel" (linear channel) and "program" (VOD asset, default).

#### Scenario: entityType channel value
- **WHEN** entityType is set to "channel"
- **THEN** the value represents a linear channel entity

#### Scenario: entityType program value
- **WHEN** entityType is set to "program"
- **THEN** the value represents a VOD program entity

### Requirement: watched action version tagged for V2
The system SHALL tag the watched action as version V2 due to the entityType parameter addition.

#### Scenario: watched action marked as V2
- **WHEN** the watched action is parsed
- **THEN** it is assigned to interface version V2

### Requirement: entityType parameter version tagged for V2
The system SHALL tag the entityType parameter as version V2 since it is new in this version.

#### Scenario: entityType param marked as V2
- **WHEN** the entityType parameter is parsed
- **THEN** it is assigned to interface version V2
