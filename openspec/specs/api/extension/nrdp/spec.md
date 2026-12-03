# NRDP Specification

## Purpose

Provides access to network device information and diagnostics for porting layers to extend Firebolt Core client.

## Requirements

### Requirement: NRDP module provides ESN retrieval
The system SHALL provide an action that returns the Electronic Serial Number provisioned on the device.

#### Scenario: Retrieve ESN
- **WHEN** the esn action is called
- **THEN** the system returns a string containing the device's Electronic Serial Number

### Requirement: NRDP module enumerates network interfaces
The system SHALL provide an action that returns information about all physical network interfaces of the device.

#### Scenario: List network interfaces
- **WHEN** the interfaces action is called
- **THEN** the system returns an array of interface objects containing name, type, protocol, enabled status, connected status, and preferred status

### Requirement: NRDP module provides interface configuration
The system SHALL provide an action that returns the IP configuration of a specified network interface.

#### Scenario: Get interface configuration
- **WHEN** the interfaceConfig action is called with an interfaceName parameter
- **THEN** the system returns an object containing ipv4Address, ipv4DNSAddresses, ipv6Addresses, and ipv6DNSAddresses

### Requirement: NRDP module provides interface statistics
The system SHALL provide an action that returns statistics for a specified network interface, including optional interfaceStats and wirelessStats objects.

#### Scenario: Get interface statistics
- **WHEN** the interfaceStatistics action is called with an interfaceName parameter
- **THEN** the system returns an object with optional interfaceStats containing tx/rx packet counts and error statistics, and optional wirelessStats containing frequency, signal quality, and throughput information

### Requirement: NRDP module provides interface details
The system SHALL provide an action that returns detailed information for a specified network interface, including SSID and BSSID for WiFi interfaces when connected.

#### Scenario: Get interface details
- **WHEN** the interfaceDetails action is called with an interfaceName parameter
- **THEN** the system returns an object containing the interface name, and optionally SSID and BSSID for WiFi interfaces

### Requirement: NRDP module notifies interface status changes
The system SHALL provide an event that notifies when the status of a named physical network interface changes.

#### Scenario: Interface status changed event
- **WHEN** a network interface's status changes
- **THEN** the system emits an event containing the interface name, enabled status, connected status, and preferred status

### Requirement: NRDP module notifies interface configuration changes
The system SHALL provide an event that notifies when the IP configuration of an interface changes.

#### Scenario: Interface configuration changed event
- **WHEN** an interface's IP configuration changes
- **THEN** the system emits an event containing the interface name, ipv4Address, ipv4DNSAddresses, ipv6Addresses, and ipv6DNSAddresses

### Requirement: NRDP module notifies interface details changes
The system SHALL provide an event that notifies when the detailed information of a network interface changes.

#### Scenario: Interface details changed event
- **WHEN** an interface's detailed information changes
- **THEN** the system emits an event containing the interface name, and optionally SSID and BSSID
