# Operation Pattern: Base Class + Typed Subclasses

**Requirement**: *Operation Pattern with Base Class and Typed Subclasses* —
non-templated base class; typed subclasses per operation; no firebolt-common
dependency.

## Why

Operations are asynchronous: the caller fires a request and gets the result
later via callback or blocking wait. A shared base class keeps the async
machinery (completion state, callbacks, timeout) in one place while typed
subclasses give each operation a compile-time-safe result type.

Templated operations (e.g., `FireboltOperation<T>`) were explicitly rejected —
they couple every call site to template machinery and are harder to extend
per-operation.

## Base Class

```cpp
// include/firebolt/crypto/v1/CryptoOperation.h
#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include "Errors.h"

namespace firebolt::crypto::v1 {

class CryptoOperation {
public:
    virtual ~CryptoOperation() = default;

    // Async success callback — base form (raw bytes).
    // Typed subclasses hide this behind a typed Then().
    virtual void Then(std::function<void(const uint8_t* data, size_t size)> callback) = 0;

    // Async error callback
    virtual void OnError(std::function<void(CryptoError error)> callback) = 0;

    // Synchronous wait with timeout (ms); false on timeout
    virtual bool get(uint8_t* outData, size_t* outSize, uint32_t timeoutMs) = 0;

    virtual bool isComplete() const = 0;
    virtual std::optional<CryptoError> getError() const = 0;
};

} // namespace firebolt::crypto::v1
```

## Typed Subclass

```cpp
// include/firebolt/crypto/v1/CryptoOperation.h (continued)
namespace firebolt::crypto::v1 {

struct LoadKeyResult { uint32_t key_id; };

class LoadKeyOperation : public CryptoOperation {
public:
    // Type-safe success callback — hides the base's raw-byte Then()
    virtual void Then(std::function<void(const LoadKeyResult& result)> callback) = 0;
};

class SignResult { uint32_t output_data_offset; uint32_t output_data_length; };

class SignOperation : public CryptoOperation {
public:
    virtual void Then(std::function<void(const SignResult& result)> callback) = 0;
};

} // namespace firebolt::crypto::v1
```

Note: subclasses override/hide the base `Then` with a typed overload. The
implementation stores the deserialized result and invokes the typed callback
on completion.

## Usage

```cpp
auto op = crypto->loadKey(request);          // LoadKeyOperation

// Async
op.Then([](const LoadKeyResult& r) { use(r.key_id); });
op.OnError([](CryptoError e) { handle(e); });

// Or sync
uint8_t buf[64]; size_t n = 0;
if (op.get(buf, &n, /*timeoutMs*/ 5000)) { /* success */ }
if (op.getError()) { /* CryptoError */ }
```

## Rules

- One typed subclass per proto operation (17 total for crypto v1).
- Subclasses add **no** new state machinery — only typed `Then` and result
  storage.
- Errors arrive via `OnError` / `getError()` as `CryptoError` — never as
  exceptions or protobuf types.
- No `#include <firebolt/common/...>` anywhere in this layer.
