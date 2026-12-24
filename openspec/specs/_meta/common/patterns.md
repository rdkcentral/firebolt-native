# Common Pattern Reference

Reference implementations for `_meta/common` requirements. Examples are drawn
from real code in this repository; surface dialects (method names, wire
format) are filled in by `_meta/<surface>/` docs.

## Pimpl Pattern (ABI Stability)

Public header — declarations only:

```cpp
// include/firebolt/core/FireboltClient.h (abridged)
class FireboltClient {
public:
    explicit FireboltClient(std::shared_ptr<IFireboltTextTransport> transport);
    ~FireboltClient();
    FireboltOperation Send(const std::string& method, const std::string& paramsJson);
private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
```

Implementation — all members and dependencies hidden:

```cpp
// src/core/FireboltClient.cpp (abridged)
struct FireboltClient::Impl {
    std::shared_ptr<IFireboltTextTransport> transport;
    std::mutex mutex;
    std::unordered_map<uint64_t, std::shared_ptr<IOperationState>> pendingRequests;
    // ... all state lives here
};
```

Rules:
- `struct Impl;` is forward-declared in the header; defined only in `.cpp`.
- No STL containers (`unordered_map`, `mutex`, `type_index`) or third-party
  headers (`nlohmann/json.hpp`) in public headers.
- Constructor/destructor are defined in `.cpp` so `Impl` is complete there.

## Transport Injection

```cpp
// Caller owns transport configuration and lifetime
auto transport = std::make_shared<WebSocketTransport>(url, options);
FireboltClient client(transport);   // or IFireboltBufferTransport for secure path
```

The client stores the transport pointer/`shared_ptr` inside `Impl` and never
constructs, discovers, or configures it. See `IFireboltTextTransport.h` and
`IFireboltBufferTransport.h` for the two transport contracts — they differ
only in message type (`std::string` vs `std::vector<uint8_t>`).

## Operation Result Pattern

```cpp
// Async
op.Then([](const BoolResult& result) { ... });
op.OnError([](const std::string& error) { ... });

// Sync with timeout
BoolResult result = op.Get(std::chrono::milliseconds(5000));
```

Reference: `include/firebolt/common/operations/BoolOperation.h` +
`src/common/operations/BoolOperation.cpp`. Every request-style API returns a
concrete operation type — never a template instantiation, never a raw
callback.

## Subscription Lifetime Pattern

```cpp
auto sub = accessibility.OnAudioDescriptionChanged(
    [](bool value, bool cancelled) { ... });
// ... later
sub.Unsubscribe();   // explicit
// or let ~Subscription() clean up
```

Reference: `include/firebolt/common/FireboltSubscription.h` and the typed
wrappers (`BoolSubscription`, `StringSubscription`, `UInt64Subscription`,
`StringArraySubscription` in `include/firebolt/common/subscriptions/`).
Subscriptions must tolerate platform-initiated cancellation (the `cancelled`
flag in callbacks).

## Testing Baseline

Unit tests construct the client/module with a mock transport
(`tests/unit/MockTransport.h` pattern in `src/crypto/client/tests/unit/`),
then drive `Send`/`Subscribe` and assert on delivered results. Cover:
success, error response, timeout, unsubscribe, and cancelled-event paths.
