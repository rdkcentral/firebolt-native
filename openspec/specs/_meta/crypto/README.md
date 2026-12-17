# Firebolt Crypto Implementation Standards

This directory contains the **meta-specification** for Firebolt crypto client
implementations. It defines the architectural standards every crypto client
must follow — not the API surface itself (that lives in
`openspec/specs/api/crypto/spec.md`), but *how* the implementation must be
structured.

## Contents

| File | Purpose |
|------|---------|
| `spec.md` | The normative requirements (9 standards) |
| `CHECKLIST.md` | Code-review checklist covering all requirements |
| `patterns.md` | Pimpl pattern reference with code examples |
| `operations.md` | Operation pattern (base class + typed subclasses) |
| `shared-buffer.md` | Shared buffer management (manual + RAII) |
| `versioning.md` | Versioned namespaces and interface inheritance |
| `errors.md` | Versioned error enum mapped to crypto.proto |

## How to Use

1. **Before writing crypto code**, read `spec.md` — every requirement is
   normative (SHALL).
2. **During implementation**, consult the matching reference doc for the
   pattern you are applying.
3. **During code review**, walk `CHECKLIST.md` — every item maps to a spec
   requirement.

## Standards at a Glance

- **Pimpl**: public headers expose no implementation details (ABI stability).
- **Versioning**: `firebolt::crypto::vN` namespaces; `IFireboltCryptoV2`
  inherits `IFireboltCryptoV1`; access via `getCryptoInterface()`.
- **Operations**: non-templated `CryptoOperation` base + typed subclasses
  (`LoadKeyOperation`, `SignOperation`, ...).
- **Shared buffers**: caller-managed POSIX shm via `SharedBuffer`, both
  manual `close()` and RAII.
- **Errors**: `CryptoError` enum class mirroring `CRYPTO_ERROR_*` proto values,
  passed through unchanged.
- **Adapter**: protobuf ↔ C++ type conversion is internal only.
- **Headers**: `include/firebolt/crypto/v1/{Types,Errors,IFireboltCrypto,CryptoOperation,SharedBuffer}.h`
  — paths are relative to the crypto client module's include root
  (`src/crypto/client/include/`).
- **No firebolt-common**: no template/header-only dependencies; self-contained
  async abstraction.

## Examples

See the reference documents for full examples. Minimal sketch:

```cpp
#include <firebolt/crypto/CryptoClient.h>
#include <firebolt/crypto/v1/IFireboltCrypto.h>

auto client = std::make_shared<firebolt::crypto::CryptoClient>(transport);
auto crypto = client->getCryptoInterface();          // std::shared_ptr<v1::IFireboltCrypto>

auto op = crypto->loadKey({.key_name = "my-key"});   // returns LoadKeyOperation
op.Then([](const firebolt::crypto::v1::LoadKeyResult& r) {
    // r.key_id
});
```
