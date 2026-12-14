---
module: Audio
baseline: V1
version: "9.0"
platform: native
stability: stable
description: |
  Provides access to device audio volume and mute control.
  Returns Wrong device class error on OTT/STB devices.

properties:
  - name: volume
    description: |
      Returns the current volume level of the device or HDMI-connected audio output device.
      Range is 0 to 100 inclusive. OTT/STB device returns Wrong device class error.
    since: "9.0.0"
    result:
      type: unsigned
      minimum: 0
      maximum: 100
      description: Volume level (0-100)
    examples:
      - description: Volume at 50%
        result: 50

  - name: mute
    description: |
      Returns the current mute state of the device or HDMI-connected audio output device.
      Mute is independent of current volume. OTT/STB device returns Wrong device class error.
    since: "9.0.0"
    result:
      type: bool
      description: Whether audio is muted
    examples:
      - description: Audio is muted
        result: true

events:
  - name: onVolumeChanged
    description: Event for when Audio.volume changed.
    since: "9.0.0"
    params: []
    payload:
      type: unsigned
      minimum: 0
      maximum: 100
      description: Volume level (0-100)
    examples:
      - description: Volume changed
        params:
          value: 50

  - name: onMuteChanged
    description: Event for when Audio.mute changed.
    since: "9.0.0"
    params: []
    payload:
      type: bool
    examples:
      - description: Mute state changed
        params:
          value: true
---
