---
module: NRDP
baseline: V1
version: "1.0"
platform: native
stability: experimental
description: |
  Provides access to network device information and diagnostics for porting layers to extend Firebolt Core client.

actions:
  - name: esn
    description: Returns the Electronic Serial Number provisioned on the device.
    since: "1.0.0"
    result:
      type: string
      description: Device's Electronic Serial Number
    examples:
      - description: Device ESN
        result: "ESN1234567890"

  - name: interfaces
    description: Returns information about all physical network interfaces of the device.
    since: "1.0.0"
    result:
      type: array
      items:
        $ref: "#/types/Interface"
    examples:
      - description: List network interfaces
        result:
          - name: "eth0"
            type: "ethernet"
            protocol: "1000base_t"
            enabled: true
            connected: true
            preferred: true

  - name: interfaceConfig
    description: Returns the IP configuration of a specified network interface.
    since: "1.0.0"
    params:
      - name: interfaceName
        type: string
        required: true
    result:
      type: object
      properties:
        - name: ipv4Address
          type: string
        - name: ipv4DNSAddresses
          type: array
          items:
            type: string
        - name: ipv6Addresses
          type: array
          items:
            type: string
        - name: ipv6DNSAddresses
          type: array
          items:
            type: string
    examples:
      - description: Get interface configuration
        params:
          interfaceName: "eth0"
        result:
          ipv4Address: "192.168.1.100"
          ipv4DNSAddresses:
            - "8.8.8.8"
            - "8.8.4.4"
          ipv6Addresses:
            - "fe80::1"
          ipv6DNSAddresses:
            - "2001:4860:4860::8888"

  - name: interfaceStatistics
    description: Returns statistics for a specified network interface, including optional interfaceStats and wirelessStats objects.
    since: "1.0.0"
    params:
      - name: interfaceName
        type: string
        required: true
    result:
      type: object
      properties:
        - name: interfaceStats
          type: object
          required: false
          properties:
            - name: txPackets
              type: integer
            - name: txError
              type: integer
            - name: txDropped
              type: integer
            - name: txFifoErrors
              type: integer
            - name: txCarrierErrors
              type: integer
            - name: rxPackets
              type: integer
            - name: rxError
              type: integer
            - name: rxDropped
              type: integer
            - name: rxFifoErrors
              type: integer
            - name: rxFrameErrors
              type: integer
            - name: linkTxBitRate
              type: integer
            - name: linkRxBitRate
              type: integer
        - name: wirelessStats
          type: object
          required: false
          properties:
            - name: wirelessFrequency
              type: integer
            - name: wirelessQuality
              type: integer
            - name: wirelessSignal
              type: string
            - name: wirelessTxBitrate
              type: integer
            - name: wirelessRxBitrate
              type: integer
            - name: wirelessInactiveTime
              type: integer
            - name: wirelessRxBytes
              type: integer
            - name: wirelessRxPackets
              type: integer
            - name: wirelessRxDropped
              type: integer
            - name: wirelessTxBytes
              type: integer
            - name: wirelessTxPackets
              type: integer
            - name: wirelessTxRetries
              type: integer
            - name: wirelessTxFailed
              type: integer
            - name: wirelessExpectedThroughput
              type: integer
    examples:
      - description: Get interface statistics
        params:
          interfaceName: "eth0"
        result:
          interfaceStats:
            txPackets: 1000
            rxPackets: 2000

  - name: interfaceDetails
    description: Returns detailed information for a specified network interface, including SSID and BSSID for WiFi interfaces when connected.
    since: "1.0.0"
    params:
      - name: interfaceName
        type: string
        required: true
    result:
      type: object
      properties:
        - name: name
          type: string
        - name: ssid
          type: string
          required: false
        - name: bssid
          type: string
          required: false
    examples:
      - description: Get interface details
        params:
          interfaceName: "wlan0"
        result:
          name: "wlan0"
          ssid: "MyWiFi"
          bssid: "00:11:22:33:44:55"

events:
  - name: onInterfaceStatusChanged
    description: Notifies when the status of a named physical network interface changes.
    since: "1.0.0"
    params: []
    payload:
      type: object
      properties:
        - name: name
          type: string
        - name: enabled
          type: boolean
        - name: connected
          type: boolean
        - name: preferred
          type: boolean
    examples:
      - description: Interface status changed event
        params:
          name: "eth0"
          enabled: true
          connected: true
          preferred: true

  - name: onInterfaceConfigChanged
    description: Notifies when the IP configuration of an interface changes.
    since: "1.0.0"
    params: []
    payload:
      type: object
      properties:
        - name: interfaceName
          type: string
        - name: ipv4Address
          type: string
        - name: ipv4DNSAddresses
          type: array
          items:
            type: string
        - name: ipv6Addresses
          type: array
          items:
            type: string
        - name: ipv6DNSAddresses
          type: array
          items:
            type: string
    examples:
      - description: Interface configuration changed event
        params:
          interfaceName: "eth0"
          ipv4Address: "192.168.1.100"
          ipv4DNSAddresses:
            - "8.8.8.8"

  - name: onInterfaceDetailsChanged
    description: Notifies when the detailed information of a network interface changes.
    since: "1.0.0"
    params: []
    payload:
      type: object
      properties:
        - name: name
          type: string
        - name: ssid
          type: string
          required: false
        - name: bssid
          type: string
          required: false
    examples:
      - description: Interface details changed event
        params:
          name: "wlan0"
          ssid: "MyWiFi"
          bssid: "00:11:22:33:44:55"

types:
  - name: Interface
    kind: object
    description: Network interface information.
    properties:
      - name: name
        type: string
        required: true
        description: Interface name
      - name: type
        type: string
        required: true
        enum:
          - ethernet
          - wifi
        description: Interface type
      - name: protocol
        type: string
        required: true
        enum:
          - unknown
          - 100base_tx
          - 1000base_t
          - 802_11ac
          - 802_11ax
          - 802_11be
        description: Interface protocol
      - name: enabled
        type: boolean
        required: true
        description: Whether the interface is enabled
      - name: connected
        type: boolean
        required: true
        description: Whether the interface is connected
      - name: preferred
        type: boolean
        required: true
        description: Whether the interface is preferred
---
