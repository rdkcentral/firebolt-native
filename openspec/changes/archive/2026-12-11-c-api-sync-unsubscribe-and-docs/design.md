# Design

## Context

The current C API implementation uses `uint64_t` as a placeholder return type for interface-level event subscriptions, but there is no corresponding unsubscribe mechanism. The C++ layer already has a robust `FireboltSubscription` class with RAII cleanup and a working `SendUnsubscribeRequest()` that sends JSON-RPC with `listen: false`. The C API tests (`test_accessibility.cpp`, `test_discovery.cpp`) already use a `SyncContext` pattern with `condition_variable` and `mutex` for blocking on async callbacks, but this pattern is not documented for general use.

See proposal.md - Why for motivation.

## Goals / Non-Goals

**Goals:**
- Enable interface-level event unsubscription using the existing `firebolt_subscription_unsubscribe()` function
- Leverage the existing C++ `FireboltSubscription` RAII semantics directly in the C API
- Document the `SyncContext` pattern already in use in tests for general developer use
- Document `user_data` usage patterns to promote consistent usage across the codebase
- Update generators to produce the new subscription handle pattern automatically

**Non-Goals:**
- Changing the C++ `FireboltSubscription` or `EventRegistry` implementation
- Adding a new global map for interface-level subscriptions (using direct pointer approach instead)
- Creating a new sync abstraction layer beyond documenting the existing pattern
- Implementing a true synchronous C API (documenting blocking wrappers for async callbacks only)

## Decisions

### Decision 1: Interface events return `firebolt_subscription_handle_t` instead of `uint64_t`

**Rationale:**
- The existing `firebolt_subscription_unsubscribe()` and `firebolt_subscription_destroy()` functions already exist and work correctly
- Using `firebolt_subscription_handle_t` creates consistency between client-level and interface-level subscriptions
- `uint64_t` was a placeholder with no associated unsubscribe mechanism

**Alternatives considered:**
- **Add interface-specific unsubscribe functions** (e.g., `firebolt_accessibility_unsubscribe_audio_description_changed()`): Would require 30 new functions across 15 interfaces, inconsistent with the existing generic unsubscribe pattern.
- **Keep `uint64_t` and add mapping**: Would require a global map to track subscriptions, adding complexity without benefit since `FireboltSubscription` already manages its own lifetime.

### Decision 2: Direct FireboltSubscription pointer as handle (Option C)

**Rationale:**
- `FireboltSubscription` is already a RAII object with proper lifetime management via `EventRegistry`
- Returning the C++ object directly as an opaque handle avoids global map overhead
- Consistent with C++ developer expectations for memory management
- Simpler implementation: just `new FireboltSubscription(std::move(sub))` and return the pointer

**Alternatives considered:**
- **Per-interface subscription maps**: More code duplication, subscription handles not interchangeable across interfaces.
- **Shared global subscription map**: Consistent with client-level pattern but interface destroy wouldn't automatically clean up subscriptions.

**Implementation:**
```cpp
firebolt_subscription_handle_t firebolt_accessibility_on_audio_description_changed(...) {
    auto subscription = interface->OnAudioDescriptionChanged(cpp_callback);
    auto* sub_ptr = new firebolt::common::FireboltSubscription(std::move(subscription));
    return reinterpret_cast<firebolt_subscription_handle_t>(sub_ptr);
}

void firebolt_subscription_unsubscribe(firebolt_subscription_handle_t handle) {
    auto* sub = reinterpret_cast<firebolt::common::FireboltSubscription*>(handle);
    sub->Unsubscribe();
}

void firebolt_subscription_destroy(firebolt_subscription_handle_t handle) {
    auto* sub = reinterpret_cast<firebolt::common::FireboltSubscription*>(handle);
    delete sub;  // RAII destructor calls Unsubscribe() if needed
}
```

### Decision 3: Document existing SyncContext pattern rather than create new utility

**Rationale:**
- The pattern already exists in `test_accessibility.cpp` and `test_discovery.cpp`
- It's a standard C++ pattern using `std::condition_variable` and `std::mutex`
- Adding a utility would require additional compilation and linkage for a simple pattern
- Documentation is sufficient - developers can copy the pattern

**Pattern to document:**
```cpp
struct SyncContext {
    std::condition_variable cv;
    std::mutex mtx;
    bool done = false;
    T result;
    firebolt_error_t error = {0};
};

// Usage
SyncContext ctx;
firebolt_api_call(..., callback, &ctx, timeout);
std::unique_lock<std::mutex> lock(ctx.mtx);
ctx.cv.wait_for(lock, std::chrono::milliseconds(timeout), [&]{ return ctx.done; });
```

### Decision 4: Document user_data as opaque context pointer with common patterns

**Rationale:**
- `user_data` is already a standard pattern in C callback APIs
- The current implementation passes it through unchanged
- Documenting common patterns (blocking wrapper, request correlation, object context) promotes consistent usage

**Patterns to document:**
| Pattern | user_data value | Use case |
|---------|----------------|----------|
| Blocking wrapper | Pointer to `SyncContext` | Block on async callback completion |
| Request correlation | Pointer to request context struct | Correlate async response with request |
| Object context | `this` pointer | Access object state in callback |
| No context | `NULL` | Callback doesn't need context |

### Decision 5: Update generators to produce subscription handle pattern

**Rationale:**
- 30 functions across 15 interfaces need the same change
- Manual updates would be error-prone and inconsistent
- Generators already exist for C headers and C implementations
- Future interfaces will automatically get the correct pattern

**Generator changes:**
- **C header generator** (`generate_c_headers.py`): Change event method return type from `uint64_t` to `firebolt_subscription_handle_t`
- **C implementation generator** (`tools/generate_c_implementations.py`): Update template to return `FireboltSubscription*` as handle instead of using a map

## Risks / Trade-offs

### Risk: Memory leaks if caller forgets to destroy subscription

**Mitigation:** This is expected for C/C++ developers who call into C++ code. The RAII destructor will clean up on `destroy()`, and EventRegistry cleanup happens on client destroy. Document the requirement clearly.

### Risk: Raw pointer handle has no validation

**Mitigation:** Null checks are already in place in `firebolt_subscription_unsubscribe()` and `firebolt_subscription_destroy()`. Double-free is prevented by the caller's responsibility. This is consistent with C++ developer expectations.

### Trade-off: No global tracking of all subscriptions

**Rationale:** Direct pointer approach doesn't enable global subscription tracking (e.g., "unsubscribe all for this interface"). This is acceptable because:
- Interface destroy already removes the interface from the handle map
- EventRegistry cleanup happens on client destroy
- Per-subscription unsubscribe is the primary use case

## Migration Plan

1. **Update generators** first so newly generated code uses the new pattern
2. **Regenerate C headers** for all 15 interfaces with new return type
3. **Regenerate C implementations** with new subscription handle pattern
4. **Update documentation** (C API README) with SyncContext and user_data patterns
5. **Update existing tests** to use `firebolt_subscription_handle_t` instead of `uint64_t`
6. **Compile and test** to ensure no regressions

No rollback strategy needed - this is an in-development API with no consumers yet.

## Open Questions

None - all design decisions are resolved and the approach is clear.
