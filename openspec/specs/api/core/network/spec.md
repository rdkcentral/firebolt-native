---
module: Network
baseline: V1
version: "9.0"
platform: both
stability: stable
description: |
  Provides access to network connectivity status.
  Apps can query network state and subscribe to connectivity changes.

properties:
  - name: connected
    description: |
      Returns the network connectivity status: true if internet-accessible,
      false otherwise.
    since: "8.0.0"
    result:
      type: bool
    examples:
      - description: Device is connected to internet
        result: true

  - name: connectedInterfaceType
    description: |
      Returns the type of the currently active (preferred) interface.
      If not connected returns type none.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/InterfaceType"
    examples:
      - description: Connected via WiFi
        result: "wifi"

  - name: wiFiSignalQuality
    description: |
      Returns information about the quality of any Wi-Fi connection.
      strength: signal RSSI in dBm. snr: signal-to-noise ratio in dB.
      Returns Not connected if Wi-Fi is not connected.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/WiFiSignalQuality"
    examples:
      - description: WiFi signal quality
        result:
          strength: -45
          snr: 30

events:
  - name: onConnectedChanged
    description: Event for when Network.connected changed.
    since: "8.0.0"
    params: []
    payload:
      type: bool
    examples:
      - description: Network connectivity changed
        params:
          value: false

types:
  - name: InterfaceType
    kind: enum
    description: Network interface type.
    values:
      - id: "none"
        description: No active interface
      - id: "ethernet"
        description: Ethernet connection
      - id: "wifi"
        description: WiFi connection

  - name: WiFiSignalQuality
    kind: object
    description: WiFi signal quality information.
    properties:
      - name: strength
        type: integer
        required: true
        description: Signal RSSI in dBm
      - name: snr
        type: integer
        required: true
        description: Signal-to-noise ratio in dB
---
