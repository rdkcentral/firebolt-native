# Proposal

## Why

The current C API has gaps in event subscription management and lacks clear documentation for async/sync patterns. Interface-level event subscriptions return `uint64_t` handles but provide no corresponding unsubscribe mechanism, forcing users to either destroy the entire interface or leak subscriptions. Additionally, while the C++ layer supports both async (`.Then()`) and sync (`.Get(timeout)`) patterns, the C API lacks utilities and documentation for common sync patterns like blocking wrappers. The `user_data` parameter exists but its purpose and usage patterns are not documented, leading to inconsistent usage across the codebase.

## What Changes

- **Interface event subscriptions return subscription handles**: Change all 30 interface-level event subscription methods (across 15 interfaces) to return `firebolt_subscription_handle_t` instead of `uint64_t`, enabling use of the existing `firebolt_subscription_unsubscribe()` and `firebolt_subscription_destroy()` functions.
- **Direct FireboltSubscription mapping**: Implement interface-level subscriptions by directly returning the C++ `FireboltSubscription` object as an opaque handle (raw pointer), leveraging existing RAII cleanup without global map overhead.
- **Sync context utility**: Provide a documented `SyncContext` pattern (or utility) for blocking on async callbacks using `condition_variable` and `mutex`, matching the pattern already used in tests.
- **User_data documentation**: Document `user_data` purpose and common usage patterns (blocking wrapper, request correlation, object context, etc.) in the C API README and header comments.
- **Generator updates**: Update the C header generator and C implementation generator to produce subscription handles instead of `uint64_t` for event methods.

## Capabilities

### New Capabilities
- `c-api-sync-helpers`: Provides utilities and documentation for sync handling patterns in the C API, including blocking wrappers for async callbacks and documented patterns for `user_data` usage.

### Modified Capabilities
- `c-api-implementation`: Add requirements for interface-level event unsubscription using `firebolt_subscription_handle_t` return types and the existing generic unsubscribe mechanism.

## Impact

- **C headers**: 30 function signatures across 15 interface headers will change from `uint64_t` return type to `firebolt_subscription_handle_t`
- **C implementation generator**: Template for event subscription methods will be updated to return subscription handles directly
- **C header generator**: Will generate event methods with `firebolt_subscription_handle_t` return type
- **Documentation**: C API README will be enhanced with sync handling patterns and `user_data` usage documentation
- **Backward compatibility**: No breaking change - the C API is still in development with no consumers yet
