# Tasks

## 1. Generator Updates

- [x] 1.1 Update C header generator to return `firebolt_subscription_handle_t` for event methods and verify the generated signatures match the new type
- [x] 1.2 Update C implementation generator template to return `FireboltSubscription*` as handle and verify the template produces the direct pointer pattern
- [x] 1.3 Add null check in generated event subscription implementations and verify invalid handles return null

## 2. Regenerate C Headers

- [x] 2.1 Run C header generator for all 15 interfaces and verify 30 event method signatures now return `firebolt_subscription_handle_t`
- [x] 2.2 Verify generated headers compile without errors by running the build on the include/firebolt/c directory

## 3. Regenerate C Implementations

- [x] 3.1 Run C implementation generator for all 15 interfaces and verify event methods return subscription handles using the direct pointer pattern
- [x] 3.2 Verify generated implementations compile by building libfirebolt-c.so
- [x] 3.3 Verify the generated unsubscribe pattern matches the design (new FireboltSubscription, move to heap, return pointer)

## 4. Update firebolt_subscription_unsubscribe() Implementation

- [x] 4.1 Implement `firebolt_subscription_unsubscribe()` to call `Unsubscribe()` on the raw pointer and verify it compiles
- [x] 4.2 Implement `firebolt_subscription_destroy()` to delete the raw pointer and verify RAII cleanup works
- [x] 4.3 Add null checks to both functions and verify they handle invalid handles gracefully

## 5. Documentation Updates

- [x] 5.1 Add SyncContext pattern documentation to include/firebolt/c/README.md with code example and verify the example compiles
- [x] 5.2 Add user_data usage patterns documentation to include/firebolt/c/README.md with table of common patterns
- [x] 5.3 Add header comments to firebolt_client.h documenting the user_data parameter purpose and verify comments are present
- [x] 5.4 Add header comments to event callback typedefs in each interface header and verify comments describe the cancelled parameter

## 6. Test Updates

- [x] 6.1 Update test_accessibility.cpp to use `firebolt_subscription_handle_t` instead of `uint64_t` for event subscriptions and verify the test compiles
- [x] 6.2 Add test case for `firebolt_subscription_unsubscribe()` in test_accessibility.cpp and verify unsubscribe works correctly
- [x] 6.3 Update test_discovery.cpp to use `firebolt_subscription_handle_t` and verify the test compiles
- [x] 6.4 Update all other C API test files to use the new handle type and verify they compile

## 7. Build and Verify

- [x] 7.1 Build libfirebolt-c.so and verify no compilation errors
- [x] 7.2 Build all C test executables and verify no linking errors
- [x] 7.3 Run C API tests and verify they pass (or skip gracefully when FIREBOLT_ENDPOINT is not set)
- [x] 7.4 Verify JSON-RPC subscription/unsubscribe messages match the expected format (listen: true/false) by checking the implementation

## 8. Release Notes

- [x] 8.1 Document the API change (uint64_t to firebolt_subscription_handle_t) in release notes
- [x] 8.2 Document the new unsubscribe capability in release notes
- [x] 8.3 Document the SyncContext and user_data patterns in release notes
