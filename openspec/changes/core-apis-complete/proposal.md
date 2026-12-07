# Proposal

## Why

The Firebolt Native C++ client library currently implements only 25 of 99 Core API methods across 13 modules. This leaves 74 methods (75% of the Core API surface) unimplemented, blocking native applications from accessing critical platform capabilities including audio control, display management, session configuration, speech synthesis, and window interaction. Completing the implementation enables full feature parity with the JavaScript client and allows native apps to leverage the complete Firebolt platform API.

## What Changes

- Add 8 new API module specifications for previously unimplemented capabilities (including TextToSpeech for backward compatibility)
- Update 8 existing API module specifications to add missing native-only methods and events
- Generate C++ headers for all 16 affected modules using the spec-driven generator
- Fix generator to properly handle enum event payloads in generated integration tests
- All new methods target native platform only (platform: native)

## Capabilities

### New Capabilities

- `api/core/app-session`: App session configuration APIs for controlling output refresh rate, Atmos lock, and low latency mode during app runtime
- `api/core/audio`: Audio volume and mute control for device audio output (native-only, returns error on OTT/STB devices), plus onVolumeChanged and onMuteChanged events
- `api/core/audio-output`: Audio output port management including connected ports detection and passthrough configuration, plus onConnectedPortsChanged and onPassthroughChanged events
- `api/core/presentation`: Presentation focus state query for apps that cannot use Wayland, plus onFocusedChanged event
- `api/core/speech-synthesis`: Modern speech synthesis engine with voice selection, utterance control (speak/cancel/pause/resume), and event notifications
- `api/core/stats`: Container memory usage statistics for monitoring user and GPU memory consumption
- `api/core/text-to-speech`: Legacy text-to-speech module deprecated in Firebolt 9.0, will be removed in Firebolt 10.0. Apps should use SpeechSynthesis instead. Included for backward compatibility.
- `api/core/window`: Window key intercept management for receiving key events when active but not focused

### Modified Capabilities

- `api/core/accessibility`: Add onAudioDescriptionChanged, onClosedCaptionsSettingsChanged, onHighContrastUIChanged, and onVoiceGuidanceSettingsChanged events for real-time accessibility setting changes
- `api/core/actions`: Add onIntent event for receiving intents from the platform
- `api/core/device`: Add timeInActiveState, chipsetId, and manufacturer methods for device lifecycle and hardware information, plus onHdrChanged and onDolbyAtmosExperienceAvailableChanged events
- `api/core/display`: Add size, maxResolution, edid, and connected methods for display physical properties and connectivity (all native-only)
- `api/core/lifecycle2`: Add close and state methods for lifecycle control and state queries
- `api/core/localization`: Add onCountryChanged, onPreferredAudioLanguagesChanged, and onPresentationLanguageChanged events for locale setting changes
- `api/core/network`: Add connectedInterfaceType and wiFiSignalQuality methods for network interface and signal quality information, plus onConnectedChanged event
- `api/core/video-output`: Add cecState, refreshRate, colorDepth, colorFormat, colorimetry, dynamicRange, quantizationRange, and followSourceFrameRate methods for comprehensive video output configuration

## Impact

- C++ generator will produce 8 new header files and update 8 existing header files
- Integration tests will be generated for all 16 modules
- Generator fix to handle enum event payloads in test generation
- Native applications gain access to 57 previously unavailable API methods and events
- Full parity with Firebolt JavaScript client's Core API surface
