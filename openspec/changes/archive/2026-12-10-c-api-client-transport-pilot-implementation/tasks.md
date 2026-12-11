# Tasks

## 1. Client Wrapper Implementation

- [x] 1.1 Implement firebolt_client_create to bridge to C++ FireboltClient and verify client handle is returned non-null for valid transport handle
- [x] 1.2 Implement firebolt_client_destroy to clean up C++ FireboltClient and verify handle is removed from handle map
- [x] 1.3 Implement firebolt_client_shutdown to call C++ shutdown and verify in-flight callbacks complete
- [x] 1.4 Implement firebolt_client_send to call C++ Send and verify operation handle is returned
- [x] 1.5 Implement firebolt_operation_get to block on C++ operation and verify result is returned on success
- [x] 1.6 Implement firebolt_operation_destroy to clean up operation state and verify handle is removed from map
- [x] 1.7 Implement firebolt_client_subscribe to call C++ Subscribe and verify subscription handle is returned
- [x] 1.8 Implement firebolt_subscription_unsubscribe to call C++ unsubscribe and verify callback is cleaned up
- [x] 1.9 Implement firebolt_subscription_destroy to clean up subscription state and verify handle is removed from map

## 2. Transport Wrapper Implementation

- [x] 2.1 Implement firebolt_text_transport_create to instantiate C++ WebSocketTransport and verify transport handle is returned non-null
- [x] 2.2 Implement firebolt_text_transport_open to call C++ transport open and verify true is returned on successful connection
- [x] 2.3 Implement firebolt_text_transport_is_connected to check C++ connection state and verify correct status is returned
- [x] 2.4 Implement firebolt_text_transport_send to call C++ transport send and verify true is returned on success
- [x] 2.5 Implement firebolt_text_transport_disconnect to call C++ transport disconnect and verify connection is closed
- [x] 2.6 Implement firebolt_text_transport_on_message_received to register C++ callback wrapper and verify C callback is invoked on messages
- [x] 2.7 Implement firebolt_text_transport_on_connection_status_changed to register C++ callback wrapper and verify C callback is invoked on status changes
- [x] 2.8 Implement firebolt_buffer_transport_create to instantiate C++ SecureTransport and verify transport handle is returned non-null
- [x] 2.9 Implement firebolt_buffer_transport_open to call C++ transport open and verify true is returned on successful connection
- [x] 2.10 Implement firebolt_buffer_transport_send to call C++ transport send and verify true is returned on success
- [x] 2.11 Implement firebolt_buffer_transport_on_message_received to register C++ callback wrapper and verify C callback is invoked on messages

## 3. Advertising Wrapper Implementation

- [x] 3.1 Implement firebolt_advertising_create to get C++ Accessibility interface from FireboltClient and verify interface handle is returned non-null
- [x] 3.2 Implement firebolt_advertising_destroy to clean up interface state and verify handle is removed from map
- [x] 3.3 Implement firebolt_advertising_advertising_id to call C++ advertisingId method and verify C struct is filled with ifa, ifa_type, and lmt fields
- [x] 3.4 Implement enum conversion for IfaType and Lmt and verify C++ enum values are correctly mapped to C enum values
- [x] 3.5 Implement firebolt_advertising_get_version_info to return version info struct and verify API version is correct

## 4. Discovery Wrapper Implementation

- [x] 4.1 Implement firebolt_discovery_create to get C++ Discovery interface from FireboltClient and verify interface handle is returned non-null
- [x] 4.2 Implement firebolt_discovery_destroy to clean up interface state and verify handle is removed from map
- [x] 4.3 Implement firebolt_discovery_watched to call C++ watched method with complex params and verify all params are correctly passed (entityId, progress, completed, watchedOn, agePolicy)
- [x] 4.4 Implement required vs optional parameter handling and verify function works with minimal required params only
- [x] 4.5 Implement shared type conversion for AgePolicy and verify shared enum is correctly handled

## 5. Accessibility Wrapper Implementation

- [x] 5.1 Implement firebolt_accessibility_create to get C++ Accessibility interface from FireboltClient and verify interface handle is returned non-null
- [x] 5.2 Implement firebolt_accessibility_destroy to clean up interface state and verify handle is removed from map
- [x] 5.3 Implement firebolt_accessibility_get_audio_description to call C++ GetAudiodescription and verify bool value is correctly returned
- [x] 5.4 Implement firebolt_accessibility_get_closed_captions_settings to call C++ GetClosedcaptionssettings and verify C struct is filled with enabled and preferredLanguages fields
- [x] 5.5 Implement array to string conversion for preferredLanguages and verify std::vector is correctly joined to comma-separated string
- [x] 5.6 Implement firebolt_accessibility_get_voice_guidance_settings to call C++ GetVoiceguidancesettings and verify C struct is filled with enabled, rate, and navigationHints fields
- [x] 5.7 Implement firebolt_accessibility_on_audio_description_changed to subscribe to C++ event and verify C callback is invoked with bool event data
- [x] 5.8 Implement firebolt_accessibility_on_closed_captions_settings_changed to subscribe to C++ event and verify C callback is invoked with struct event data
- [x] 5.9 Implement firebolt_accessibility_on_voice_guidance_settings_changed to subscribe to C++ event and verify C callback is invoked with struct event data
- [x] 5.10 Implement event cancellation handling and verify C callback is invoked with cancelled=true when subscription is cancelled

## 6. Build System Integration

- [x] 6.1 Update src/c/CMakeLists.txt to compile firebolt_client.cpp and verify library builds without errors
- [x] 6.2 Update src/c/CMakeLists.txt to compile firebolt_transport.cpp and verify library builds without errors
- [x] 6.3 Update src/c/CMakeLists.txt to compile firebolt_advertising.cpp and verify library builds without errors
- [x] 6.4 Update src/c/CMakeLists.txt to compile firebolt_discovery.cpp and verify library builds without errors
- [x] 6.5 Update src/c/CMakeLists.txt to compile firebolt_accessibility.cpp and verify library builds without errors
- [x] 6.6 Verify libfirebolt-c.so links correctly against libfirebolt-core-client.so and libfirebolt-common.so

## 7. Testing

- [x] 7.1 Create tests/c/test_client.cpp with client lifecycle tests and verify all tests pass
- [x] 7.2 Create tests/c/test_client.cpp with send operation tests and verify blocking get works correctly
- [x] 7.3 Create tests/c/test_transport.cpp with WebSocket transport tests and verify connection and send work correctly
- [x] 7.4 Create tests/c/test_advertising.cpp with advertisingId tests and verify structured response is correctly returned
- [x] 7.5 Create tests/c/test_discovery.cpp with watched tests and verify complex params are correctly passed
- [x] 7.6 Create tests/c/test_accessibility.cpp with property getter tests and verify bool and struct results are correctly returned
- [x] 7.7 Create tests/c/test_accessibility.cpp with event subscription tests and verify callbacks are invoked with correct data
- [x] 7.8 Update tests/c/CMakeLists.txt to build all test executables and verify tests compile and link correctly
- [x] 7.9 Run all C tests and verify they pass with a mock or real backend

## 8. Documentation

- [x] 8.1 Update include/firebolt/c/README.md with client usage examples and verify examples compile
- [x] 8.2 Update include/firebolt/c/README.md with transport usage examples and verify examples compile
- [x] 8.3 Document handle lifecycle (create/destroy) in each header and verify documentation is clear
- [x] 8.4 Document string ownership rules in headers and verify documentation is accurate
- [x] 8.5 Create implementation patterns document summarizing learnings from pilot and verify patterns are clearly described

## 9. Code Generation Evaluation

- [x] 9.1 Review implemented patterns for common abstractions and document which patterns are repetitive
- [x] 9.2 Evaluate complexity of type conversion patterns and document which conversions are simple vs complex
- [x] 9.3 Assess whether code generation would reduce maintenance burden and document recommendation
- [x] 9.4 If code generation is warranted, create proposal for generator implementation; if not, document rationale for handwriting remaining interfaces
