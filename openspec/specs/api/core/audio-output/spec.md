---
module: AudioOutput
baseline: V1
version: "9.0"
platform: native
stability: stable
description: |
  Provides access to audio output port configuration.
  Apps can query connected ports and passthrough settings.

properties:
  - name: connectedPorts
    description: |
      Returns the ports into which audio output devices are connected.
      Type spdif represents coax and/or optical. On a TV device, hdmi represents ARC and eARC.
    since: "9.0.0"
    result:
      type: array
      items:
        $ref: "#/types/AudioPort"
      description: Unordered list of connected audio ports
    examples:
      - description: HDMI and speakers connected
        result:
          - "hdmi"
          - "speakers"

  - name: passthrough
    description: |
      Returns whether an AC-3 or E-AC-3 audio stream would be sent directly to the HDMI
      or eARC output without modification and decoded by a downstream device, based on
      the user's sound mode preference and the capabilities of the sink presented in the EDID.
    since: "9.0.0"
    result:
      type: bool
      description: Whether passthrough is enabled
    examples:
      - description: Passthrough enabled
        result: true

events:
  - name: onConnectedPortsChanged
    description: Event for when AudioOutput.connectedPorts changed.
    since: "9.0.0"
    params: []
    payload:
      type: array
      items:
        $ref: "#/types/AudioPort"
      description: Unordered list of connected audio ports
    examples:
      - description: Connected ports changed
        params:
          - "hdmi"
          - "speakers"

  - name: onPassthroughChanged
    description: Event for when AudioOutput.passthrough changed.
    since: "9.0.0"
    params: []
    payload:
      type: bool
    examples:
      - description: Passthrough state changed
        params: true

types:
  - name: AudioPort
    kind: enum
    description: Audio output port type.
    values:
      - id: "speakers"
        description: Built-in speakers
      - id: "spdif"
        description: SPDIF (coax or optical)
      - id: "analog"
        description: Analog audio output
      - id: "hdmi"
        description: HDMI/ARC/eARC output
      - id: "bluetooth"
        description: Bluetooth audio output
---
