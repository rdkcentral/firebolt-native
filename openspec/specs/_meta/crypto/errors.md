# Error Handling: Versioned Enum Mirroring crypto.proto

**Requirement**: *Error Handling with Versioned Enum* — `CryptoError` is a
scoped enum in the versioned namespace whose values match `CRYPTO_ERROR_*`
exactly; errors pass through unchanged.

## Why

The gateway is the authority on crypto errors. The client must not invent,
remap, or swallow them — a `CRYPTO_ERROR_INVALID_KEY_ID` on the wire must
surface to the caller as the same condition. Keeping numeric parity with the
proto makes the adapter a trivial cast and eliminates translation bugs.

## Enum

```cpp
// include/firebolt/crypto/v1/Errors.h
#pragma once

namespace firebolt::crypto::v1 {

enum class CryptoError : int32_t {
    NONE = 0,                          // CRYPTO_ERROR_NONE
    AUTHENTICATION_FAILED = 1,         // CRYPTO_ERROR_AUTHENTICATION_FAILED
    INVALID_PARAMETERS = 2,            // CRYPTO_ERROR_INVALID_PARAMETERS
    OPERATION_FAILED = 3,              // CRYPTO_ERROR_OPERATION_FAILED
    LOCATOR_NOT_AVAILABLE = 4,         // CRYPTO_ERROR_LOCATOR_NOT_AVAILABLE
    INVALID_KEY_NAME = 5,              // CRYPTO_ERROR_INVALID_KEY_NAME
    INVALID_KEY_TYPE = 6,              // CRYPTO_ERROR_INVALID_KEY_TYPE
    INVALID_KEY_ID = 7,                // CRYPTO_ERROR_INVALID_KEY_ID
    INVALID_SESSION_STATE = 8,         // CRYPTO_ERROR_INVALID_SESSION_STATE
    INVALID_INIT_DATA = 9,             // CRYPTO_ERROR_INVALID_INIT_DATA
    OVERSIZED_INPUT_DATA = 10,         // CRYPTO_ERROR_OVERSIZED_INPUT_DATA
    BUFFER_OVERFLOW = 11,              // CRYPTO_ERROR_BUFFER_OVERFLOW
    KEY_PROVISION_ERROR = 12,          // CRYPTO_ERROR_KEY_PROVISION_ERROR
    SEALED_KEY_EXPORT_ERROR = 13,      // CRYPTO_ERROR_SEALED_KEY_EXPORT_ERROR
};

const char* toString(CryptoError error);

} // namespace firebolt::crypto::v1
```

Values are taken verbatim from `crypto.proto` (`CRYPTO_ERROR_*`). If the proto
gains codes, append new enumerators with the same numeric values — never
renumber.

## Adapter Mapping

```cpp
// internal adapter — trivial because values are identical
CryptoError fromProto(firebolt::crypto::CryptoError protoErr) {
    return static_cast<CryptoError>(static_cast<int32_t>(protoErr));
}
```

Because `CryptoError` is `enum class : int32_t` with matching values, the
conversion is a `static_cast` — no table, no switch, no drift.

## Propagation

```cpp
// Operation implementation, on CryptoResponse receipt:
if (response.error() != CRYPTO_ERROR_NONE) {
    completeWithError(fromProto(response.error()));   // pass through
    return;
}
// ... unpack payload
```

- Transport-level failures (disconnect, timeout) map to
  `CryptoError::OPERATION_FAILED` or a transport error surfaced via
  `OnError` — they are **not** proto `CryptoError` values.
- `NONE` means success; it is never delivered as an error.
- Per-operation specific errors are whatever the gateway returns — the client
  documents none of its own.

## toString

```cpp
const char* toString(CryptoError e) {
    switch (e) {
        case CryptoError::NONE:                  return "NONE";
        case CryptoError::AUTHENTICATION_FAILED: return "AUTHENTICATION_FAILED";
        // ... one case per enumerator
        default:                                 return "UNKNOWN";
    }
}
```

## Rules

- `enum class`, `int32_t` underlying type, versioned namespace.
- Numeric parity with proto is mandatory — verify against `crypto.proto`.
- Errors surface via `OnError` callback / `getError()` / `get()` return —
  never via C++ exceptions for gateway-reported failures.
