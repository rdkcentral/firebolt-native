---
module: VideoOutput
baseline: V1
version: "9.0"
platform: both
stability: stable
description: |
  Provides access to video output configuration.
  Apps can query and subscribe to video output resolution changes.

properties:
  - name: resolution
    description: |
      Returns the width and height of the video signal on the video output, in pixels.
      Typically used by a streaming app to determine the highest resolution of video to select.
      OTT/STB device: returns the video resolution over HDMI.
      TV device: returns the resolution of the panel.
    since: "8.0.0"
    result:
      $ref: "#/types/VideoResolution"
    examples:
      - description: Device output resolution is 4K
        result:
          width: 3840
          height: 2160

  - name: hdcp
    description: |
      Returns the current state of output protection on the video output.
      OTT/STB device: returns the negotiated HDCP version on the video output, or none if an encrypted connection has not been made between the OTT/STB device and any attached TV.
      TV device: returns direct.
    since: "9.0.0"
    result:
      $ref: "#/types/HdcpType"
    examples:
      - description: HDCP 2.2 negotiated
        result: "hdcp2.2"

  - name: cecState
    description: |
      Returns whether the output of the OTT/STB device is actively being displayed on the TV.
      OTT/STB device: returns the current state of the HDMI CEC connection.
      active: the TV is on and the OTT/STB device is the active source.
      inactive: the TV is off or the OTT/STB device is not the active source.
      unsupported: CEC is not enabled on the TV.
      TV device: returns Wrong device class error.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/CecState"
    examples:
      - description: CEC active
        result: "active"

  - name: refreshRate
    description: |
      Returns the refresh rate of the video signal on the video output, in Hz.
      OTT/STB device: returns the refresh rate, or 0 if no TV is attached.
      TV device: returns the compositor refresh rate currently used to output content to the integrated display.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/RefreshRate"
    examples:
      - description: 60Hz refresh rate
        result: "60"

  - name: colorDepth
    description: |
      Returns the video color depth being used on the video output, in bits.
      OTT/STB device: in addition, returns 0 when a display is not connected over HDMI.
      TV device: does not return 0.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/ColorDepth"
    examples:
      - description: 10-bit color depth
        result: "10"

  - name: colorFormat
    description: |
      Returns the current color format of the video signal on the active video output port or integrated display.
      OTT/STB device: in addition, returns none when a display is not connected over HDMI.
      TV device: does not return none.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/ColorFormat"
    examples:
      - description: YCbCr 4:2:0
        result: "ycbcr420"

  - name: colorimetry
    description: |
      Returns the current colorimetry value of the video signal on the active video output port or integrated display.
      OTT/STB device: in addition, returns none when a display is not connected over HDMI.
      TV device: does not return none.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/Colorimetry"
    examples:
      - description: BT.709 colorimetry
        result: "bt709"

  - name: dynamicRange
    description: |
      Returns the current dynamic range format of the video signal on the video output.
      OTT/STB device: in addition, returns none when a display is not connected over HDMI.
      TV device: does not return none.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/DynamicRange"
    examples:
      - description: HDR10 dynamic range
        result: "hdr10"

  - name: quantizationRange
    description: |
      Returns the quantization range used on the video output.
      OTT/STB device: in addition, returns none when a display is not connected over HDMI.
      TV device: does not return none.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/QuantizationRange"
    examples:
      - description: Full range
        result: "full"

  - name: followSourceFrameRate
    description: |
      Returns the user preference of whether dynamically changing the refresh rate
      of the video signal on the HDMI output is allowed.
      disabled: HDMI output refresh rate is set to some fixed value.
      manual: HDMI output refresh rate can be set by an application.
      auto: HDMI output refresh rate automatically follows the frame rate of currently playing video.
    since: "9.0.0"
    platform: native
    result:
      $ref: "#/types/FollowSourceFrameRate"
    examples:
      - description: Auto follow source frame rate
        result: "auto"

events:
  - name: onResolutionChanged
    description: Event for when VideoOutput.resolution changed.
    since: "8.0.0"
    params: []
    payload:
      $ref: "#/types/VideoResolution"
    examples:
      - description: Resolution changed to 1080p
        params:
          width: 1920
          height: 1080

  - name: onHdcpChanged
    description: |
      Event for when VideoOutput.hdcp changed.
      Returns the current state of output protection on the video output.
      OTT/STB device: returns the negotiated HDCP version on the video output, or none if an encrypted connection has not been made between the OTT/STB device and any attached TV.
      TV device: returns direct.
    since: "9.0.0"
    params: []
    payload:
      $ref: "#/types/HdcpType"
    examples:
      - description: HDCP state changed
        params:
          "hdcp1.4"

types:
  - name: VideoResolution
    description: |
      Video resolution output in pixels (object with width and height).
      Allowed width/height combinations: (720, 480), (720, 576), (1280, 720), (1920, 1080), (3840, 2160).
    properties:
      - name: width
        type: unsigned
        description: The width of the video resolution in pixels
      - name: height
        type: unsigned
        description: The height of the video resolution in pixels

  - name: HdcpType
    kind: enum
    description: HDCP output protection state
    values:
      - id: "hdcp1.4"
        description: HDCP 1.4 negotiated
      - id: "hdcp2.2"
        description: HDCP 2.2 negotiated
      - id: "none"
        description: No encrypted connection established
      - id: "direct"
        description: Direct connection (TV device)

  - name: CecState
    kind: enum
    description: HDMI CEC connection state
    values:
      - id: "active"
        description: TV is on and device is active source
      - id: "inactive"
        description: TV is off or device is not active source
      - id: "unsupported"
        description: CEC is not enabled on TV

  - name: RefreshRate
    kind: enum
    description: Video signal refresh rate in Hz
    values:
      - id: "0"
        description: No signal (OTT/STB with no TV)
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

  - name: ColorDepth
    kind: enum
    description: Video color depth in bits
    values:
      - id: "0"
        description: No display connected (OTT/STB only)
      - id: "8"
        description: 8-bit color
      - id: "10"
        description: 10-bit color
      - id: "12"
        description: 12-bit color

  - name: ColorFormat
    kind: enum
    description: Video color format
    values:
      - id: "ycbcr420"
        description: YCbCr 4:2:0
      - id: "ycbcr422"
        description: YCbCr 4:2:2
      - id: "ycbcr444"
        description: YCbCr 4:4:4
      - id: "rgb444"
        description: RGB 4:4:4
      - id: "none"
        description: No display connected (OTT/STB only)

  - name: Colorimetry
    kind: enum
    description: Video colorimetry
    values:
      - id: "bt2020rgb"
        description: BT.2020 RGB
      - id: "bt2020ycc"
        description: BT.2020 YCC
      - id: "bt709"
        description: BT.709
      - id: "oprgb"
        description: opRGB
      - id: "none"
        description: No display connected (OTT/STB only)

  - name: DynamicRange
    kind: enum
    description: Video dynamic range format
    values:
      - id: "hdr10"
        description: HDR10
      - id: "hdr10plus"
        description: HDR10+
      - id: "dolbyVision"
        description: Dolby Vision
      - id: "hlg"
        description: HLG
      - id: "sdr"
        description: SDR
      - id: "none"
        description: No display connected (OTT/STB only)

  - name: QuantizationRange
    kind: enum
    description: Video quantization range
    values:
      - id: "limited"
        description: Limited range (16-235)
      - id: "full"
        description: Full range (0-255)
      - id: "none"
        description: No display connected (OTT/STB only)

  - name: FollowSourceFrameRate
    kind: enum
    description: User preference for dynamic refresh rate
    values:
      - id: "disabled"
        description: Fixed refresh rate
      - id: "manual"
        description: App-controlled refresh rate
      - id: "auto"
        description: Automatically follow source frame rate
---
