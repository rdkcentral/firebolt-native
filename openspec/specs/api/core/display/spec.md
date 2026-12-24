---
module: Display
baseline: V1
version: "9.0"
platform: both
stability: stable
description: |
  Provides access to display capabilities.
  Some APIs are web-only, some are native-only, some are both.

actions:
  - name: colorimetry
    description: |
      Returns an unordered list of colorimetry values supported by the attached TV or integral display.
      Returns an empty list if no TV is attached.
    since: "9.0.0"
    platform: web
    result:
      type: array
      items:
        $ref: "#/types/ColorimetryValue"
    examples:
      - description: Display supports BT.709 and BT.2020
        result:
          - "bt709"
          - "bt2020"

  - name: videoResolutions
    description: |
      Returns an unordered list of HD video resolutions and frame rates supported by the attached TV or integral display.
      Returns an empty list if no TV is attached.
    since: "9.0.0"
    platform: web
    result:
      type: array
      items:
        $ref: "#/types/VideoResolution"
    examples:
      - description: Display supports 1080p60 and 2160p60
        result:
          - "1080p60"
          - "2160p60"

  - name: size
    description: |
      Returns the physical dimensions of the connected or integral display, in centimeters.
      Returns 0, 0 on a OTT/STB device when a display is not connected over HDMI.
      Typical values: 43" - 97, 56; 55" - 123, 71; 65" - 145, 83.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/PhysicalSize"
    examples:
      - description: 55 inch display
        result:
          width: 123
          height: 71

  - name: maxResolution
    description: |
      Returns the physical/native resolution of the connected or integral display, in pixels.
      Returns 0, 0 on a OTT/STB device when a display is not connected over HDMI.
      Typical values: HD Ready - 1280, 720; Full HD - 1920, 1080; UHD - 3840, 2160.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/Resolution"
    examples:
      - description: 4K display
        result:
          width: 3840
          height: 2160

  - name: edid
    description: |
      Returns the EDID (and extensions) of the connected or integral display, as a Base64 encoded string.
      Returns an empty string, "", on a OTT/STB device when a display is not connected over HDMI.
    since: "9.0.0"
    platform: native
    result:
      type: string
    examples:
      - description: EDID data
        result: "AP///////wAQ..."

  - name: connected
    description: |
      Returns whether the device is currently connected to an external or integrated display.
      Most apps should instead use VideoOutput.hdcp for display connectivity.
      OTT/STB device: returns true if a TV is connected over HDMI (by hot plug detect pin 19), otherwise returns false.
      TV device: returns true.
    since: "9.0.0"
    platform: native
    result:
      type: bool
    examples:
      - description: Display connected
        result: true

types:
  - name: ColorimetryValue
    kind: enum
    description: Colorimetry standard.
    values:
      - id: "bt709"
        description: BT.709 colorimetry
      - id: "bt2020"
        description: BT.2020 colorimetry

  - name: VideoResolution
    kind: enum
    description: HD video resolution and frame rate.
    values:
      - id: "720p50"
        description: 720p at 50Hz
      - id: "720p60"
        description: 720p at 60Hz
      - id: "1080p50"
        description: 1080p at 50Hz
      - id: "1080p60"
        description: 1080p at 60Hz
      - id: "2160p50"
        description: 2160p at 50Hz
      - id: "2160p60"
        description: 2160p at 60Hz

  - name: PhysicalSize
    kind: object
    description: Physical display dimensions in centimeters.
    properties:
      - name: width
        type: unsigned
        required: true
        description: Width in centimeters
      - name: height
        type: unsigned
        required: true
        description: Height in centimeters

  - name: Resolution
    kind: object
    description: Display resolution in pixels.
    properties:
      - name: width
        type: unsigned
        required: true
        description: Width in pixels
      - name: height
        type: unsigned
        required: true
        description: Height in pixels
---
