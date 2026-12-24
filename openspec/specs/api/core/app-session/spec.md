---
module: AppSession
baseline: V1
version: "9.0"
platform: native
stability: stable
description: |
  Provides app session configuration APIs for controlling output settings
  during app runtime. Settings persist only for the duration of the app session.

actions:
  - name: setOutputRefreshRate
    description: |
      Sets the refresh rate of the video signal on the HDMI output in Hz,
      for the duration of the App Session. This API will have no effect on a TV.
    since: "9.0.0"
    params:
      - name: rate
        type:
          $ref: "#/types/RefreshRate"
        required: true
        description: Target refresh rate in Hz
    result: null
    examples:
      - description: Set refresh rate to 60Hz
        params:
          rate: "60"
        result: null

  - name: setAtmosLock
    description: |
      Sets Atmos Lock mode for the duration of the App Session.
      When enabled, locks the audio output to Dolby Atmos format.
    since: "9.0.0"
    params:
      - name: atmosLock
        type: bool
        required: true
        description: Whether to enable Atmos Lock mode
    result: null
    examples:
      - description: Enable Atmos Lock
        params:
          atmosLock: true
        result: null

  - name: setLowLatencyMode
    description: |
      Sets HDMI low latency mode for the duration of the App Session.
      When enabled, reduces video processing latency on the HDMI output.
    since: "9.0.0"
    params:
      - name: lowLatencyMode
        type: bool
        required: true
        description: Whether to enable low latency mode
    result: null
    examples:
      - description: Enable low latency mode
        params:
          lowLatencyMode: true
        result: null

types:
  - name: RefreshRate
    kind: enum
    description: Video signal refresh rate in Hz.
    values:
      - id: "23.976"
        description: 23.976 Hz (film)
      - id: "24"
        description: 24 Hz (film)
      - id: "25"
        description: 25 Hz (PAL)
      - id: "29.97"
        description: 29.97 Hz (NTSC)
      - id: "30"
        description: 30 Hz
      - id: "50"
        description: 50 Hz (PAL)
      - id: "59.94"
        description: 59.94 Hz (NTSC)
      - id: "60"
        description: 60 Hz
---
