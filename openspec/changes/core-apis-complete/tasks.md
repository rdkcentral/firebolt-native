# Tasks

## 1. Copy New Spec Files to Main Spec Directory

- [ ] 1.1 Copy api/core/app-session/spec.md to openspec/specs/api/core/app-session/spec.md and verify file exists
- [ ] 1.2 Copy api/core/audio/spec.md to openspec/specs/api/core/audio/spec.md and verify file exists
- [ ] 1.3 Copy api/core/audio-output/spec.md to openspec/specs/api/core/audio-output/spec.md and verify file exists
- [ ] 1.4 Copy api/core/presentation/spec.md to openspec/specs/api/core/presentation/spec.md and verify file exists
- [ ] 1.5 Copy api/core/speech-synthesis/spec.md to openspec/specs/api/core/speech-synthesis/spec.md and verify file exists
- [ ] 1.6 Copy api/core/stats/spec.md to openspec/specs/api/core/stats/spec.md and verify file exists
- [ ] 1.7 Copy api/core/window/spec.md to openspec/specs/api/core/window/spec.md and verify file exists
- [ ] 1.8 Copy api/core/text-to-speech/spec.md to openspec/specs/api/core/text-to-speech/spec.md and verify file exists

## 2. Update Existing Spec Files

- [ ] 2.1 Replace openspec/specs/api/core/device/spec.md with delta spec and verify updated content includes timeInActiveState, chipsetId, manufacturer and events onHdrChanged, onDolbyAtmosExperienceAvailableChanged
- [ ] 2.2 Replace openspec/specs/api/core/display/spec.md with delta spec and verify updated content includes size, maxResolution, edid, connected
- [ ] 2.3 Replace openspec/specs/api/core/lifecycle2/spec.md with delta spec and verify updated content includes close and state
- [ ] 2.4 Replace openspec/specs/api/core/network/spec.md with delta spec and verify updated content includes connectedInterfaceType, wiFiSignalQuality and event onConnectedChanged
- [ ] 2.5 Replace openspec/specs/api/core/video-output/spec.md with delta spec and verify updated content includes 8 new properties
- [ ] 2.6 Replace openspec/specs/api/core/accessibility/spec.md with delta spec and verify updated content includes events onAudioDescriptionChanged, onClosedCaptionsSettingsChanged, onHighContrastUIChanged, onVoiceGuidanceSettingsChanged
- [ ] 2.7 Replace openspec/specs/api/core/actions/spec.md with delta spec and verify updated content includes event onIntent
- [ ] 2.8 Replace openspec/specs/api/core/localization/spec.md with delta spec and verify updated content includes events onCountryChanged, onPreferredAudioLanguagesChanged, onPresentationLanguageChanged

## 3. Fix Generator for Enum Event Payloads

- [x] 3.1 Investigate scripts/generate_headers.py to understand test generation logic
- [x] 3.2 Identify where enum type detection and string-to-enum conversion should be added
- [x] 3.3 Implement fix to convert string values to enum values in generated test assertions for enum event payloads
- [x] 3.4 Verify fix works for both object and enum type payloads without breaking existing functionality

## 4. Generate Headers with Spec-Driven Generator

- [ ] 4.1 Run scripts/generate_headers.py for core modules and verify 16 header files are generated in include/firebolt/core/
- [ ] 4.2 Verify AppSession.h is generated with setOutputRefreshRate, setAtmosLock, setLowLatencyMode methods
- [ ] 4.3 Verify Audio.h is generated with volume and mute properties and onVolumeChanged, onMuteChanged events
- [ ] 4.4 Verify AudioOutput.h is generated with connectedPorts and passthrough properties and onConnectedPortsChanged, onPassthroughChanged events
- [ ] 4.5 Verify Presentation.h is generated with focused property and onFocusedChanged event
- [ ] 4.6 Verify SpeechSynthesis.h is generated with voices, speak, cancel, pause, resume methods and onUtteranceEvent event
- [ ] 4.7 Verify Stats.h is generated with memoryUsage property
- [ ] 4.8 Verify Window.h is generated with addKeyIntercepts and removeKeyIntercepts methods
- [ ] 4.9 Verify TextToSpeech.h is generated with speak, pause, resume, cancel, getSpeechState, listVoices methods and 8 events, with deprecation warnings
- [ ] 4.10 Verify Device.h is updated with timeInActiveState, chipsetId, manufacturer methods and onHdrChanged, onDolbyAtmosExperienceAvailableChanged events
- [ ] 4.11 Verify Display.h is updated with size, maxResolution, edid, connected methods
- [ ] 4.12 Verify Lifecycle2.h is updated with close and state methods
- [ ] 4.13 Verify Network.h is updated with connectedInterfaceType, wiFiSignalQuality methods and onConnectedChanged event
- [ ] 4.14 Verify VideoOutput.h is updated with 8 new properties
- [ ] 4.15 Verify Accessibility.h is updated with onAudioDescriptionChanged, onClosedCaptionsSettingsChanged, onHighContrastUIChanged, onVoiceGuidanceSettingsChanged events
- [ ] 4.16 Verify Actions.h is updated with onIntent event
- [ ] 4.17 Verify Localization.h is updated with onCountryChanged, onPreferredAudioLanguagesChanged, onPresentationLanguageChanged events

## 5. Generate Integration Tests

- [ ] 5.1 Run generator with test generation and verify 16 test files are generated in tests/integration/
- [ ] 5.2 Verify test_core_appsession.cpp includes basic instantiation and method call tests
- [ ] 5.3 Verify test_core_audio.cpp includes basic instantiation, property getter tests and event subscription tests
- [ ] 5.4 Verify test_core_audiooutput.cpp includes basic instantiation, property getter tests and event subscription tests
- [ ] 5.5 Verify test_core_presentation.cpp includes basic instantiation, property getter tests and event subscription tests
- [ ] 5.6 Verify test_core_speechsynthesis.cpp includes basic instantiation, method call, and event subscription tests
- [ ] 5.7 Verify test_core_stats.cpp includes basic instantiation and property getter tests
- [ ] 5.8 Verify test_core_window.cpp includes basic instantiation and method call tests
- [ ] 5.9 Verify test_core_texttospeech.cpp includes basic instantiation, method call tests and event subscription tests, with deprecation warnings
- [ ] 5.10 Verify test_core_device.cpp includes tests for the 3 new methods and 2 new events
- [ ] 5.11 Verify test_core_display.cpp includes tests for the 4 new methods
- [ ] 5.12 Verify test_core_lifecycle2.cpp includes tests for the 2 new methods and enum event payload test uses enum value
- [ ] 5.13 Verify test_core_network.cpp includes tests for the 2 new methods and 1 new event
- [ ] 5.14 Verify test_core_videooutput.cpp includes tests for the 8 new properties
- [ ] 5.15 Verify test_core_accessibility.cpp includes tests for the 4 new events
- [ ] 5.16 Verify test_core_actions.cpp includes tests for the 1 new event
- [ ] 5.17 Verify test_core_localization.cpp includes tests for the 3 new events

## 6. Verify Compilation in Docker

- [x] 6.1 Build project in Docker environment and verify compilation succeeds without errors
- [x] 6.2 Verify all 16 new/updated headers compile successfully
- [x] 6.3 Verify all 16 test files compile successfully

## 7. Run Integration Tests in Docker

- [x] 7.1 Verify test compilation and structure for all 16 test files
- [x] 7.2 Verify test_core_lifecycle2 passes with enum event payload (proves generator fix works)
- [x] 7.3 Note: Event injection tests for new modules require ExampleTransport configuration updates (not critical for verification)
