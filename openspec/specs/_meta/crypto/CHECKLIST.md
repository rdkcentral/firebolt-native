# Crypto Implementation Review Checklist

Use this checklist when reviewing any crypto client code. Each item maps to a
requirement in `spec.md`.

## Pimpl / ABI Compatibility

- [ ] Public headers contain only declarations, forward declarations, and
      standard library types — no implementation members or private headers.
- [ ] `CryptoClient` holds implementation behind `class Impl;` +
      `std::unique_ptr<Impl>` (or equivalent indirection).
- [ ] Implementation class is defined in a private/internal header, not
      installed publicly.
- [ ] No STL types with unstable ABI (e.g., `std::string` is fine; avoid
      exposing `std::filesystem::path` etc. across the boundary where avoidable).

## Versioning

- [ ] All public types live in the flat `firebolt::crypto` namespace.
- [ ] The baseline interface is the unversioned `IFireboltCrypto`, obtained
      via `getCryptoInterfaceV1()`.
- [ ] New API versions use suffixed names in the same namespace
      (`IFireboltCryptoV2 : public IFireboltCrypto`, `TypesV2.h`,
      `getCryptoInterfaceV2()`).
- [ ] Published headers are frozen; breaking type changes ship in new
      suffixed headers, never by mutating a shipped one.

## Operation Pattern

- [ ] Every operation returns a typed subclass of `CryptoOperation`
      (e.g., `LoadKeyOperation`), never a raw callback or void.
- [ ] Subclasses are **not** template instantiations.
- [ ] Base class provides `Then()`, `OnError()`, `get(timeout)`,
      `isComplete()`, `getError()`.
- [ ] `Then()` callback receives the operation-specific result type.
- [ ] Operations do not depend on firebolt-common or external async
      libraries.

## Shared Buffer

- [ ] `SharedBuffer` supports manual `close()` and RAII auto-close in the
      destructor.
- [ ] `data()`/`size()` expose the mapped POSIX shared memory.
- [ ] `bufferId()`/`name()` expose the wire `buffer_id` and shm name for the
      adapter layer.
- [ ] Operations on a closed buffer fail cleanly (no UB, no crash).
- [ ] Large data paths use the shared buffer, not socket transport.

## Errors

- [ ] `CryptoError` is a scoped enum (`enum class`) in `firebolt::crypto`.
- [ ] Numeric values match `crypto.proto` `CRYPTO_ERROR_*` exactly.
- [ ] `toString(CryptoError)` (or equivalent) exists for debugging.
- [ ] Proto error values pass through to callers unchanged — no remapping or
      swallowing.

## Adapter Layer

- [ ] No protobuf types appear in public headers.
- [ ] All proto↔C++ conversion is centralized in an adapter (internal).
- [ ] camelCase API field names map correctly to proto snake_case fields
      (e.g., `keyName`→`locator`, `keyParam`→`algorithm`,
      `peerPublicKeyId`→`public_key_id`, `numOfBytes`→`number_of_bytes`).

## Header Organization

- [ ] Headers live flat under `include/firebolt/crypto/` with separate
      headers for `Types.h`, `Errors.h`, `IFireboltCrypto.h`,
      `CryptoOperation.h`, `SharedBuffer.h`, `CryptoClient.h`.
- [ ] A consumer can include only the headers it needs (e.g., just
      `IFireboltCrypto.h`) without pulling in unrelated types.

## Interface Lifetime

- [ ] `getCryptoInterfaceV1()` returns `std::shared_ptr<IFireboltCrypto>` and
      caches the instance.
- [ ] Interface cannot outlive the `CryptoClient` (weak_ptr or equivalent
      guard).

## General

- [ ] No `#include` of firebolt-common headers anywhere in crypto client code.
- [ ] New crypto features follow the same flat header layout; breaking type
      changes use suffixed headers (`TypesV2.h`).
- [ ] Public API docs/comments accompany new methods.
