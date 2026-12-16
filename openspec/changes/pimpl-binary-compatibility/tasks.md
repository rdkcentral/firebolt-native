# Tasks

## 1. Core Infrastructure Updates

- [x] 1.1 Update FireboltOperation to non-templated version returning std::string and verify compilation succeeds
- [x] 1.2 Refactor FireboltClient.h to use Pimpl pattern (add struct Impl; and std::unique_ptr<Impl> m_impl;) and verify header compiles
- [x] 1.3 Create FireboltClient::Impl struct in .cpp with all private members (m_transport, m_mutex, m_pendingRequests, etc.) and verify build succeeds
- [x] 1.4 Move FireboltClient template method implementations (Send, Subscribe) to non-templated methods in .cpp and verify build succeeds
- [x] 1.5 Remove nlohmann/json.hpp and STL container includes from FireboltClient.h and verify header only includes necessary types
- [x] 1.6 Update FireboltClient constructor to initialize Impl and verify construction works
- [x] 1.7 Update FireboltClient destructor to properly destroy Impl and verify no memory leaks
- [x] 1.8 Increment src/core/SO_VERSION and verify CMake uses new version for libfirebolt-core
- [x] 1.9 Remove GetInterface<T>() template from FireboltClient.h for ABI compatibility
- [x] 1.10 Update all module helper functions (Device, Lifecycle, Discovery, Accessibility, Actions, Advertising, Audio, AudioOutput, Display, Localization, Metrics, Network, Presentation, Shared, SpeechSynthesis, Stats, TextToSpeech, VideoOutput, Window, Lifecycle2) to manage their own interface instances without GetInterface
- [x] 1.11 Build libfirebolt-core and verify shared library is created with correct SO_VERSION

## 2. Common Library Updates

- [x] 2.1 Review IOperationState, EventRegistry, and StateFactory for any public headers needing Pimpl and document findings
- [x] 2.2 Apply Pimpl to any public classes in libfirebolt-common if needed and verify build succeeds
- [x] 2.3 Ensure libfirebolt-common headers do not expose nlohmann/json or STL containers and verify header-only utility status
- [x] 2.4 Build libfirebolt-common and verify shared library is created

## 3. Common Operation Types

- [x] 3.1 Create BoolOperation.h in include/firebolt/common/operations/ with Pimpl pattern
- [x] 3.2 Create BoolOperation.cpp in src/common/operations/ with implementation
- [x] 3.3 Create StringOperation.h in include/firebolt/common/operations/ with Pimpl pattern
- [x] 3.4 Create StringOperation.cpp in src/common/operations/ with implementation
- [x] 3.5 Create IntOperation.h in include/firebolt/common/operations/ with Pimpl pattern
- [x] 3.6 Create IntOperation.cpp in src/common/operations/ with implementation
- [x] 3.7 Create DoubleOperation.h in include/firebolt/common/operations/ with Pimpl pattern
- [x] 3.8 Create DoubleOperation.cpp in src/common/operations/ with implementation
- [x] 3.9 Create UInt64Operation.h in include/firebolt/common/operations/ with Pimpl pattern
- [x] 3.10 Create UInt64Operation.cpp in src/common/operations/ with implementation
- [x] 3.11 Build libfirebolt-common with all common operation types and verify no compilation errors

## 4. Common Subscription Types

- [x] 4.1 Create ISubscriptionState.h in include/firebolt/common/ with interface for subscription lifecycle management
- [x] 4.2 Create BoolSubscription.h in include/firebolt/common/subscriptions/ with Pimpl pattern
- [x] 4.3 Create BoolSubscription.cpp in src/common/subscriptions/ with implementation
- [x] 4.4 Create StringSubscription.h in include/firebolt/common/subscriptions/ with Pimpl pattern
- [x] 4.5 Create StringSubscription.cpp in src/common/subscriptions/ with implementation
- [x] 4.6 Convert FireboltSubscription.h to use ISubscriptionState with Pimpl pattern
- [x] 4.7 Create FireboltSubscription.cpp with implementation moved from header
- [x] 4.8 Remove EventRegistry and other implementation details from FireboltSubscription.h
- [x] 4.9 Build libfirebolt-common with BoolSubscription and StringSubscription and verify no compilation errors
- [x] 4.10 Create UInt64Subscription.h in include/firebolt/common/subscriptions/ with Pimpl pattern
- [x] 4.11 Create UInt64Subscription.cpp in src/common/subscriptions/ with implementation
- [x] 4.12 Build libfirebolt-common with all subscription types (Bool, String, UInt64) and verify no compilation errors

## 4c. Update Module Headers to Use Typed Subscription Wrappers

- [x] 4c.1 Update Presentation.OnFocusedChanged() to return BoolSubscription with cancelled parameter
- [x] 4c.2 Update Network.OnConnectedChanged() to return BoolSubscription with cancelled parameter
- [x] 4c.3 Update Audio.OnVolumeChanged() to return UInt64Subscription with cancelled parameter
- [x] 4c.4 Update Audio.OnMuteChanged() to return BoolSubscription with cancelled parameter
- [x] 4c.5 Update AudioOutput.OnPassthroughChanged() to return BoolSubscription with cancelled parameter
- [x] 4c.5b Update StringArraySubscription callback signatures to include cancelled parameter in Localization and AudioOutput
- [x] 4c.6 Update Device.OnNameChanged() to return StringSubscription with cancelled parameter
- [x] 4c.7 Update Device.OnDolbyAtmosExperienceAvailableChanged() to return BoolSubscription with cancelled parameter
- [x] 4c.8 Update Localization.OnCountryChanged() to return StringSubscription with cancelled parameter
- [x] 4c.9 Update Localization.OnPresentationLanguageChanged() to return StringSubscription with cancelled parameter
- [x] 4c.10 Update TextToSpeech.OnWillSpeak() to return UInt64Subscription with cancelled parameter
- [x] 4c.11 Update TextToSpeech.OnSpeechStart() to return UInt64Subscription with cancelled parameter
- [x] 4c.12 Update TextToSpeech.OnSpeechPause() to return UInt64Subscription with cancelled parameter
- [x] 4c.13 Update TextToSpeech.OnSpeechResume() to return UInt64Subscription with cancelled parameter
- [x] 4c.14 Update TextToSpeech.OnSpeechComplete() to return UInt64Subscription with cancelled parameter
- [x] 4c.15 Update TextToSpeech.OnSpeechInterrupted() to return UInt64Subscription with cancelled parameter
- [x] 4c.16 Update TextToSpeech.OnNetworkError() to return UInt64Subscription with cancelled parameter
- [x] 4c.17 Update TextToSpeech.OnPlaybackError() to return UInt64Subscription with cancelled parameter
- [x] 4c.18 Update Accessibility.OnAudioDescriptionChanged() to return BoolSubscription with cancelled parameter
- [x] 4c.19 Update Accessibility.OnHighContrastUIChanged() to return BoolSubscription with cancelled parameter
- [x] 4c.20 Build libfirebolt-core with all typed subscription wrappers and verify no compilation errors

## 5. Common JSON Utility Types (FireboltObject)

- [x] 5.1 Convert FireboltObject.h to use Pimpl pattern with Impl struct and std::unique_ptr<Impl>
- [x] 5.2 Remove template methods from FireboltObject.h (no .get<T>(), .set<T>())
- [x] 5.3 Add explicit type overloads to FireboltObject (string, int32_t, uint32_t, int64_t, uint64_t, bool, double, vector<string>)
- [x] 5.4 Update FireboltObject.cpp to hide nlohmann::json in Impl struct
- [x] 5.5 Implement getObject() and setObject() for nested object support
- [x] 5.6 Update all .cpp files in src/core/ to use explicit overloads instead of .get<T>()
- [x] 5.7 Update all .cpp files in src/extension/ to use explicit overloads instead of .get<T>()
- [ ] 5.8 Update all .cpp files in src/secure/ to use explicit overloads instead of .get<T>()
- [x] 5.9 Build libfirebolt-common and verify FireboltObject compiles with no template usage

## 6. Module Class Conversions

- [x] 6.1 Convert Discovery.h to Pimpl pattern (struct Impl; and std::unique_ptr<Impl>) and verify header compiles
- [x] 6.2 Create Discovery::Impl struct in Discovery.cpp with FireboltClient* instead of FireboltClient& and verify build succeeds
- [x] 6.3 Move Discovery method implementations to .cpp and verify all methods compile
- [x] 6.4 Update Discovery constructor to initialize Impl with client pointer and verify construction works
- [x] 6.5 Convert DiscoveryV2.h to Pimpl pattern and verify header compiles
- [x] 6.6 Create DiscoveryV2::Impl struct in DiscoveryV2.cpp and verify build succeeds
- [x] 6.7 Convert Device.h to Pimpl pattern and verify header compiles
- [x] 6.8 Create Device::Impl struct in Device.cpp with FireboltClient* and verify build succeeds
- [x] 6.9 Move Device method implementations to .cpp and verify all methods compile
- [x] 6.10 Convert Lifecycle.h to Pimpl pattern (currently inline) and verify header compiles
- [x] 6.11 Create Lifecycle.cpp with Lifecycle::Impl struct and move all implementations from header and verify build succeeds
- [x] 6.12 Convert Accessibility to Pimpl pattern and remove templated API
- [x] 6.13 Convert Actions to Pimpl pattern and remove templated API
- [x] 6.14 Convert AppSession to Pimpl pattern and remove templated API
- [x] 6.15 Convert Audio to Pimpl pattern and remove templated API
- [x] 6.16 Convert AudioOutput to Pimpl pattern and remove templated API
- [x] 6.17 Convert Display to Pimpl pattern and remove templated API
- [x] 6.18 Convert Localization to Pimpl pattern and remove templated API
- [x] 6.19 Convert Metrics to Pimpl pattern and remove templated API
- [x] 6.20 Convert Network to Pimpl pattern and remove templated API
- [x] 6.21 Convert Presentation to Pimpl pattern and remove templated API
- [x] 6.22 Convert Shared to Pimpl pattern and remove templated API
- [x] 6.23 Convert SpeechSynthesis to Pimpl pattern and remove templated API
- [x] 6.24 Convert Stats to Pimpl pattern and remove templated API
- [x] 6.25 Convert TextToSpeech to Pimpl pattern and remove templated API
- [x] 6.26 Convert VideoOutput to Pimpl pattern and remove templated API
- [x] 6.27 Convert Window to Pimpl pattern and remove templated API
- [x] 6.28 Convert Lifecycle2 to Pimpl pattern and remove templated API
- [x] 6.29 Build libfirebolt-core with all module classes converted and verify no compilation errors

## 7. Custom Operation Types

- [x] 7.1 Create HdrCapabilitiesOperation in Device.h with Pimpl pattern
- [x] 7.2 Implement HdrCapabilitiesOperation in Device.cpp with JSON parsing
- [x] 7.3 Update Device.GetHdr() to return HdrCapabilitiesOperation
- [x] 7.4 Update Device methods to use common operation types (BoolOperation for GetDolbyAtmosExperienceAvailable, StringOperation for GetName, etc.)
- [x] 7.5 Create AdvertisingIdOperation in Advertising.h with Pimpl pattern
- [x] 7.6 Implement AdvertisingIdOperation in Advertising.cpp with JSON parsing
- [x] 7.7 Update Advertising.Advertisingid() to return AdvertisingIdOperation
- [x] 7.8 Create custom operation types for Accessibility (ClosedCaptionsSettingsOperation, VoiceGuidanceSettingsOperation)
- [x] 7.9 Metrics fixed - uses FireboltOperation instead of BoolOperation for null return types (per spec)
- [x] 7.10 Create custom operation types for Display (PhysicalSizeOperation, MaxResolutionOperation)
- [x] 7.11 Create custom operation types for Actions (IntentPayloadOperation)
- [x] 7.13 Window fixed - uses FireboltOperation instead of BoolOperation (per spec - null return)
- [x] 7.14 Build libfirebolt-core with Actions and Window changes and verify no compilation errors
- [x] 7.12 Build libfirebolt-core with Metrics, Display, Actions, and Window changes and verify no compilation errors

## 7b. Custom Subscription Types (Module-Specific)

- [x] 7b.1 Create StringArraySubscription in include/firebolt/common/subscriptions/ with Pimpl pattern
- [x] 7b.2 Create StringArraySubscription.cpp in src/common/subscriptions/ with implementation
- [x] 7b.3 Update Localization.h to use common StringArraySubscription for onPreferredAudioLanguagesChanged
- [x] 7b.4 Update AudioOutput.h to use common StringArraySubscription for onConnectedPortsChanged
- [x] 7b.5 Update Localization.cpp to use common StringArraySubscription
- [x] 7b.6 Update AudioOutput.cpp to use common StringArraySubscription
- [x] 7b.7 Build libfirebolt-common with StringArraySubscription and verify no compilation errors
- [x] 7b.8 Create VideoResolutionSubscription in VideoOutput.h with Pimpl pattern for onResolutionChanged event
- [x] 7b.9 Implement VideoResolutionSubscription in VideoOutput.cpp with JSON parsing for VideoResolution object
- [x] 7b.10 Update VideoOutput.OnResolutionChanged() to return VideoResolutionSubscription
- [x] 7b.11 Create HdrCapabilitiesSubscription in VideoOutput.h with Pimpl pattern for onHdcpChanged event
- [x] 7b.12 Implement HdrCapabilitiesSubscription in VideoOutput.cpp with JSON parsing for HdrCapabilities object
- [x] 7b.13 Update VideoOutput.OnHdcpChanged() to return HdrCapabilitiesSubscription
- [x] 7b.14 Create HdrCapabilitiesSubscription in Device.h with Pimpl pattern for onHdrChanged event
- [x] 7b.15 Implement HdrCapabilitiesSubscription in Device.cpp with JSON parsing for HdrCapabilities object
- [x] 7b.16 Update Device.OnHdrChanged() to return HdrCapabilitiesSubscription
- [ ] 7b.17 Create ClosedCaptionsSettingsSubscription in Accessibility.h with Pimpl pattern for onClosedCaptionsSettingsChanged event
- [ ] 7b.18 Implement ClosedCaptionsSettingsSubscription in Accessibility.cpp with JSON parsing for ClosedCaptionsSettings object
- [ ] 7b.19 Update Accessibility.OnClosedCaptionsSettingsChanged() to return ClosedCaptionsSettingsSubscription
- [ ] 7b.20 Create VoiceGuidanceSettingsSubscription in Accessibility.h with Pimpl pattern for onVoiceGuidanceSettingsChanged event
- [ ] 7b.21 Implement VoiceGuidanceSettingsSubscription in Accessibility.cpp with JSON parsing for VoiceGuidanceSettings object
- [ ] 7b.22 Update Accessibility.OnVoiceGuidanceSettingsChanged() to return VoiceGuidanceSettingsSubscription
- [ ] 7b.23 Build libfirebolt-core with all custom subscription types and verify no compilation errors
- [ ] 7b.19 Create VoiceGuidanceSettingsSubscription in Accessibility.h with Pimpl pattern for onVoiceGuidanceSettingsChanged event
- [ ] 7b.20 Implement VoiceGuidanceSettingsSubscription in Accessibility.cpp with JSON parsing for VoiceGuidanceSettings object
- [ ] 7b.21 Update Accessibility.OnVoiceGuidanceSettingsChanged() to return VoiceGuidanceSettingsSubscription
- [ ] 7b.22 Build libfirebolt-core with all custom subscription types and verify no compilation errors

## 8. Model Infrastructure Updates

- [x] 8.1 Remove FireboltModel<T> CRTP base class from Accessibility (ClosedCaptionsSettings, VoiceGuidanceSettings)
- [x] 8.2 Remove FireboltModel<T> CRTP base class from remaining modules (Metrics, Display, Window, VideoOutput, TextToSpeech, Stats, SpeechSynthesis, Network, Lifecycle2)
- [x] 8.3 FireboltObject uses Pimpl with no templates - safe to keep in public headers (ABI-stable)
- [x] 8.4 Update existing hand-written models to use Pimpl with typed accessor methods (optional - FireboltObject is now safe in headers)
- [x] 8.5 Ensure model read()/write() methods are preserved for internal JSON handling and verify JSON parsing works
- [x] 8.6 Remove JsonRpcResult.h (unused legacy header)
- [ ] 8.7 Remove FireboltModel.h (BLOCKED - still used by extensions NRDP/Larboard and secure client Lifecycle)

## 9. Code Generator Updates

- [ ] 9.1 Review spec-header-generator source code and document current template structure
- [ ] 9.2 Update generator templates to output Pimpl-compatible model headers (struct Impl; and std::unique_ptr<Impl>) and verify generated headers compile
- [ ] 9.3 Update generator to output model .cpp files with Impl struct containing field storage and read()/write() methods and verify generated .cpp files compile
- [ ] 9.4 Update generator to output public typed accessor methods (getState(), setState(), etc.) in model headers and verify accessors compile
- [ ] 9.5 Update generator to output custom operation classes for module-specific return types
- [ ] 9.6 Update generator to output interface headers that use common and custom operation types
- [ ] 9.7 Update generator to use pointer to client in Impl instead of reference and verify generated code compiles
- [ ] 9.8 Regenerate all core API models and interfaces using updated generator and verify all generated headers and .cpp files compile
- [ ] 9.9 Build libfirebolt-core with regenerated models and interfaces and verify no compilation errors

## 10. Testing and Verification

- [ ] 10.1 Write unit tests for FireboltClient Pimpl implementation and verify all tests pass
- [ ] 10.2 Write unit tests for module class Pimpl implementations (Discovery, Device, etc.) and verify all tests pass
- [ ] 10.3 Write unit tests for model Pimpl implementations with typed accessors and verify all tests pass
- [ ] 10.4 Write unit tests for common operation types (BoolOperation, StringOperation, etc.) and verify all tests pass
- [ ] 10.5 Write unit tests for custom operation types (AdvertisingIdOperation, HdrCapabilitiesOperation, etc.) and verify all tests pass
- [ ] 10.6 Write unit tests for common subscription types (BoolSubscription, StringSubscription, UInt64Subscription) and verify all tests pass
- [ ] 10.7 Write unit tests for custom subscription types (StringArraySubscription, VideoResolutionSubscription, HdrCapabilitiesSubscription, etc.) and verify all tests pass
- [ ] 10.8 Write integration test that loads libfirebolt-core and verifies ABI stability (e.g., compile against old header, run with new library) and verify test passes
- [ ] 10.9 Test generated interface operation types and verify sync (op.Get()) and async (op.Then(callback)) patterns work correctly
- [ ] 10.10 Verify no nlohmann/json or STL container includes remain in public headers by scanning include/firebolt/ directory
- [ ] 10.11 Verify FireboltModel<T> and FireboltObject are not in public headers by scanning include/firebolt/ directory
- [ ] 10.12 Run full test suite and verify all tests pass
- [ ] 10.13 Build release binaries and verify shared library is distributable

## 11. Documentation

- [ ] 11.1 Update API documentation to reflect typed accessor methods on models and verify documentation builds
- [ ] 11.2 Update API documentation to reflect custom operation types and verify documentation builds
- [ ] 11.3 Update API documentation to reflect sync (op.Get()) and async (op.Then(callback)) patterns and verify documentation builds
- [ ] 11.4 Update API documentation to reflect subscription types (BoolSubscription, StringSubscription, UInt64Subscription, and custom subscription wrappers) and typed event callbacks and verify documentation builds
- [ ] 11.5 Update build documentation to reflect new compiled library distribution model and verify build instructions work
- [ ] 11.6 Document SO_VERSION management process and verify documentation is clear
