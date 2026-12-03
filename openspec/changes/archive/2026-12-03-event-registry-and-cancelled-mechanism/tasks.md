# Tasks

## 1. EventRegistry Implementation

- [x] 1.1 Create EventRegistry.h with SharedSubscription and CallbackHandle structures and verify the file compiles
  - Define SharedSubscription struct with listenerCount, callbacks vector, gatewaySubscribed bool, and gatewayRequestId uint64_t
  - Define CallbackHandle struct with handleId uint64_t, callback std::function<void(const std::string&)>, and active bool
  - Add AddListener, RemoveListener, DeliverEvent, CancelSubscription, and CancelAll method declarations
  - Add std::mutex m_mutex member for thread safety
  - Add std::unordered_map<std::string, SharedSubscription> m_subscriptions member
  - Verification: File compiles without errors

- [x] 1.2 Implement EventRegistry.cpp with core subscription management and verify unit tests pass
  - Implement AddListener to return handleId and bool indicating whether gateway call is needed
  - Implement RemoveListener to return bool indicating whether gateway unsubscribe is needed
  - Implement DeliverEvent to dispatch event JSON to all active callbacks with cancelled=false
  - Implement CancelSubscription to deliver cancelled=true to all callbacks and remove from registry
  - Implement CancelAll to deliver cancelled=true to all subscriptions and clear registry
  - Add thread safety with mutex locks around all operations
  - Verification: Unit tests for AddListener, RemoveListener, DeliverEvent, CancelSubscription, and CancelAll pass

## 2. FireboltClient Integration

- [x] 2.1 Update FireboltClient.h to include EventRegistry and connection status handling and verify the file compiles
  - Add #include for EventRegistry.h
  - Add EventRegistry m_eventRegistry member
  - Add OnConnectionStatusChanged(bool connected, const std::string& errorInfo) method declaration
  - Remove m_subscriptions and m_subscriptionMethods maps (replaced by EventRegistry)
  - Verification: File compiles without errors

- [x] 2.2 Update FireboltClient constructor to register for connection status changes and verify the registration is called
  - Register FireboltClient::OnConnectionStatusChanged as callback on m_transport->onConnectionStatusChanged
  - Use MessageCallbackWrapper pattern for lifetime safety
  - Verification: Connection status callback is registered in constructor

- [x] 2.3 Implement FireboltClient::OnConnectionStatusChanged and verify it calls EventRegistry::CancelAll on disconnect
  - Check if connected is false
  - Call m_eventRegistry.CancelAll() to deliver cancelled=true to all subscriptions
  - Verification: Unit test simulates disconnect and verifies all subscriptions receive cancelled=true

- [x] 2.4 Update FireboltClient::Subscribe<T> to use EventRegistry and verify multi-listener optimization works
  - Call EventRegistry::AddListener with event name and type-erased callback
  - If AddListener returns needsGatewayCall=true, send subscribe request with {"listen": true} params
  - If AddListener returns needsGatewayCall=false, skip gateway call
  - On error response, call EventRegistry::CancelSubscription(event)
  - Return FireboltSubscription with handleId instead of ISubscriptionState
  - Verification: Integration test shows only one gateway call for three listeners on same event

- [x] 2.5 Update FireboltClient::BuildJsonRpcRequest to support listen parameter and verify the JSON format is correct
  - Change params parameter from string to accept listen boolean
  - Build params object with {"listen": true} or {"listen": false} based on parameter
  - Verification: Unit test verifies subscribe request contains "listen": true and unsubscribe contains "listen": false

- [x] 2.6 Update FireboltClient::OnTransportMessage to handle subscription failures and verify cancellation is triggered
  - On error response for a subscription request, extract event from m_subscriptionMethods
  - Call EventRegistry::CancelSubscription(event) to deliver cancelled=true to listeners
  - Remove event from m_subscriptionMethods
  - Verification: Integration test sends error response and verifies listeners receive cancelled=true

## 3. FireboltSubscription Update

- [x] 3.1 Update FireboltSubscription.h to use handleId-based approach and verify the file compiles
  - Replace std::shared_ptr<ISubscriptionState> m_state with uint64_t m_handleId
  - Add EventRegistry& m_registry member reference
  - Add std::string m_event member
  - Update constructor to accept handleId, event, and registry reference
  - Update Unsubscribe to call m_registry.RemoveListener(m_event, m_handleId)
  - Update IsValid and IsActive to query registry
  - Verification: File compiles without errors

- [x] 3.2 Update FireboltSubscription move operations to handle new members and verify move semantics work correctly
  - Update move constructor to transfer handleId, event, and registry reference
  - Update move assignment operator to handle existing subscription cleanup
  - Verification: Unit test verifies move operations correctly transfer ownership

## 4. Remove ISubscriptionState

- [x] 4.1 Remove ISubscriptionState.h and verify no compilation errors in remaining files
  - Delete include/firebolt/common/ISubscriptionState.h
  - Remove #include references from FireboltSubscription.h and FireboltClient.h
  - Verification: Project compiles without ISubscriptionState references

- [x] 4.2 Remove SubscriptionState.cpp and verify library builds successfully
  - Delete src/common/src/SubscriptionState.cpp
  - Remove SubscriptionState.h if it exists
  - Verification: libfirebolt-common builds without SubscriptionState

## 5. Update Header Generator

- [x] 5.1 Update spec-header-generator to generate event callbacks with cancelled parameter and verify generated headers include the parameter
  - Modify event method signature template to include bool cancelled parameter
  - Update event registration in generated implementation to pass cancelled=false
  - Verification: Regenerated Lifecycle2.h shows OnStateChanged signature with bool cancelled

- [x] 5.2 Update spec-header-generator spec to document cancelled parameter requirement and verify the spec is valid
  - Add requirement for cancelled parameter in event callback signatures
  - Add scenario verifying generated headers include cancelled parameter
  - Verification: openspec validate passes on spec-header-generator spec

## 6. Regenerate Module Headers

- [x] 6.1 Regenerate Accessibility.h with new callback signature and verify the file compiles
  - Run scripts/generate_headers.py
  - Verify On* methods include bool cancelled parameter
  - Verification: Accessibility.h compiles without errors

- [x] 6.2 Regenerate Actions.h with new callback signature and verify the file compiles
  - Verify On* methods include bool cancelled parameter
  - Verification: Actions.h compiles without errors

- [x] 6.3 Regenerate Advertising.h with new callback signature and verify the file compiles
  - Verify On* methods include bool cancelled parameter
  - Verification: Advertising.h compiles without errors

- [x] 6.4 Regenerate Device.h with new callback signature and verify the file compiles
  - Verify OnNameChanged includes bool cancelled parameter
  - Verification: Device.h compiles without errors

- [x] 6.5 Regenerate Discovery.h with new callback signature and verify the file compiles
  - Verify On* methods include bool cancelled parameter
  - Verification: Discovery.h compiles without errors

- [x] 6.6 Regenerate Display.h with new callback signature and verify the file compiles
  - Verify On* methods include bool cancelled parameter
  - Verification: Display.h compiles without errors

- [x] 6.7 Regenerate Lifecycle2.h with new callback signature and verify the file compiles
  - Verify OnStateChanged includes bool cancelled parameter
  - Verification: Lifecycle2.h compiles without errors

- [x] 6.8 Regenerate Localization.h with new callback signature and verify the file compiles
  - Verify OnTimeZoneChanged includes bool cancelled parameter
  - Verification: Localization.h compiles without errors

- [x] 6.9 Regenerate Metrics.h with new callback signature and verify the file compiles
  - Verify On* methods include bool cancelled parameter
  - Verification: Metrics.h compiles without errors

- [x] 6.10 Regenerate Network.h with new callback signature and verify the file compiles
  - Verify On* methods include bool cancelled parameter
  - Verification: Network.h compiles without errors

- [x] 6.11 Regenerate Shared.h with new callback signature and verify the file compiles
  - Verify On* methods include bool cancelled parameter
  - Verification: Shared.h compiles without errors

- [x] 6.12 Regenerate VideoOutput.h with new callback signature and verify the file compiles
  - Verify OnResolutionChanged and OnHdcpChanged include bool cancelled parameter
  - Verification: VideoOutput.h compiles without errors

## 7. Update Integration Tests

- [x] 7.1 Update test_core_lifecycle2.cpp to handle cancelled parameter and verify the test passes
  - Update OnStateChanged lambda to accept bool cancelled parameter
  - Add assertion that cancelled is false in normal event delivery
  - Verification: test_core_lifecycle2 passes

- [x] 7.2 Add test for multi-listener optimization in test_core_lifecycle2 and verify only one gateway call occurs
  - Subscribe three listeners to onStateChanged
  - Inject subscribe responses and verify only one request was sent
  - Verification: Test shows single gateway call for multiple listeners

- [x] 7.3 Add test for connection disconnect cancellation in test_core_lifecycle2 and verify listeners receive cancelled=true
  - Subscribe to onStateChanged
  - Simulate transport disconnect via onConnectionStatusChanged(false)
  - Verify listener receives cancelled=true
  - Verification: Test passes with cancelled=true delivered

- [x] 7.4 Add test for subscription failure cancellation in test_core_lifecycle2 and verify listeners receive cancelled=true
  - Subscribe to onStateChanged
  - Inject error response for subscribe request
  - Verify listener receives cancelled=true
  - Verification: Test passes with cancelled=true delivered

- [x] 7.5 Add test for wire protocol compliance in test_core_lifecycle2 and verify listen parameter is present
  - Subscribe to onStateChanged
  - Verify request JSON contains "listen": true in params
  - Unsubscribe and verify request JSON contains "listen": false in params
  - Verification: Test passes with correct wire protocol

- [x] 7.6 Update remaining integration test files (accessibility, actions, advertising, device, discovery, display, localization, metrics, network, shared, videooutput) and verify all tests pass
  - Update event lambdas to accept bool cancelled parameter
  - Add cancelled=false assertions
  - Verification: All integration tests pass
