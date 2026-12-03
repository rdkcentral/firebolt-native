# Larboard Specification

## Purpose

Provides access to YouTube certification scope information for porting layers to extend Firebolt Core client.

## Requirements

### Requirement: Larboard module provides certification scope
The system SHALL provide an action that returns the YouTube Certification Scope applicable to this device.

#### Scenario: Retrieve certification scope
- **WHEN** the certScope action is called
- **THEN** the system returns a string containing the applicable YouTube certification scope
