# Firebolt Crypto Implementation Standards

This directory contains the **crypto-surface meta-specification** — only the
standards unique to crypto. Cross-surface standards (Pimpl/ABI, header
hygiene, transport injection, no-templates, operation/subscription lifecycle,
testing baseline, conventions) are owned by `_meta/common` and MUST also be
followed; read `openspec/specs/_meta/common/spec.md` alongside this spec.

The API surface itself lives in `openspec/specs/api/crypto/spec.md`.

## Contents

| File | Purpose |
|------|---------|
| `spec.md` | The normative crypto-specific requirements |
| `CHECKLIST.md` | Crypto-specific review items (pair with `_meta/common/CHECKLIST.md`) |
| `patterns.md` | Pointer to `_meta/common` Pimpl reference + crypto application notes |
| `operations.md` | Operation pattern (base class + typed subclasses) |
| `shared-buffer.md` | Shared buffer management (manual + RAII) |
| `versioning.md` | Flat namespace and suffixed interface versioning |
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
- **Versioning**: flat `firebolt::crypto` namespace; the baseline
  `IFireboltCrypto` is obtained via `getCryptoInterfaceV1()`; future versions
  use suffixed names (`IFireboltCryptoV2`, `TypesV2.h`, `getCryptoInterfaceV2()`).
- **Operations**: non-templated `CryptoOperation` base + typed subclasses
  (`LoadKeyOperation`, `SignOperation`, ...).
- **Shared buffers**: caller-managed POSIX shm via `SharedBuffer`, both
  manual `close()` and RAII.
- **Errors**: `CryptoError` enum class mirroring `CRYPTO_ERROR_*` proto values,
  passed through unchanged.
- **Adapter**: protobuf ↔ C++ type conversion is internal only.
- **Headers**: `include/firebolt/crypto/{Types,Errors,IFireboltCrypto,CryptoOperation,SharedBuffer,CryptoClient}.h`
  — flat layout; paths are relative to the crypto client module's include
  root (`src/crypto/client/include/`).
- **No firebolt-common**: no template/header-only dependencies; self-contained
  async abstraction.

## Examples

See the reference documents for full examples. Minimal sketch:

```cpp
#include <firebolt/crypto/CryptoClient.h>
#include <firebolt/crypto/IFireboltCrypto.h>

namespace fc = firebolt::crypto;

auto client = std::make_shared<fc::CryptoClient>(transport);
auto crypto = client->getCryptoInterfaceV1();  // std::shared_ptr<fc::IFireboltCrypto>

fc::LoadKeyRequest req;
req.keyName = "my-key";
auto op = crypto->loadKey(req);               // returns LoadKeyOperation
op.Then([](const fc::LoadKeyResult& r) {
    // r.keyId
});
```
