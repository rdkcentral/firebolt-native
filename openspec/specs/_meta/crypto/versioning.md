# Flat Namespace and Suffixed Versioning

**Requirement**: *Flat Namespace and Suffixed Versioning* — public API lives
in the flat `firebolt::crypto` namespace; each new version uses suffixed
names (`IFireboltCryptoV2`, `TypesV2.h`, `getCryptoInterfaceV2()`) and its
interface inherits the previous one.

## Why

Crypto is a long-lived API surface. Parameters will be added, methods
deprecated, behavior extended. A single flat namespace keeps the include
surface small (`#include <firebolt/crypto/IFireboltCrypto.h>` just works);
suffixed names let `IFireboltCrypto` (v1) and `IFireboltCryptoV2` coexist in
one binary; interface inheritance lets `V2` extend `V1` without breaking
existing consumers — the standard C++ ABI-evolution pattern for this SDK.

This is the policy chosen in the crypto client design
(`openspec/changes/archive/2026-12-17-crypto-client-spec/design.md`): V1 is
the implicit baseline in the flat namespace.

## Layout

```
include/firebolt/crypto/
├── CryptoClient.h              # top-level client (Pimpl)
├── IFireboltCrypto.h           # v1 baseline interface (unversioned name)
├── Types.h                     # v1 request/response structs — FROZEN once shipped
├── CryptoOperation.h           # operation base + typed subclasses
├── SharedBuffer.h              # shared memory handle
├── Errors.h                    # CryptoError
└── Export.h                    # symbol visibility

# added when needed:
├── TypesV2.h                   # v2 types; v1 Types.h stays untouched
├── IFireboltCryptoV2.h         # inherits IFireboltCrypto
└── ...
```

## v1 Interface (baseline)

```cpp
// include/firebolt/crypto/IFireboltCrypto.h
namespace firebolt::crypto {

class IFireboltCrypto {
public:
    virtual ~IFireboltCrypto() = default;

    // Key management
    virtual LoadKeyOperation     loadKey(const LoadKeyRequest& r) = 0;
    virtual KeyExistsOperation   keyExists(const KeyExistsRequest& r) = 0;
    virtual UnloadKeyOperation   unloadKey(uint32_t keyId) = 0;
    virtual FlushKeysOperation   flushKeys() = 0;

    // Key generation / derivation
    virtual GenerateKeyPairOperation  generateKeyPair(const GenerateKeyPairRequest& r) = 0;
    virtual DeriveSessionKeysOperation deriveSessionKeys(const DeriveSessionKeysRequest& r) = 0;
    virtual GenerateKeyOperation      generateKey(const GenerateKeyRequest& r) = 0;
    virtual GetKeyInfoOperation       getKeyInfo(uint32_t keyId) = 0;

    // Import / export
    virtual ImportKeyOperation  importKey(const ImportKeyRequest& r) = 0;
    virtual ExportKeyOperation  exportKey(const ExportKeyRequest& r) = 0;

    // Crypto operations (SharedBuffer + offset/length params)
    virtual SignOperation     sign(const SignRequest& r) = 0;
    virtual VerifyOperation   verify(const VerifyRequest& r) = 0;
    virtual EncryptOperation  encrypt(const EncryptRequest& r) = 0;
    virtual DecryptOperation  decrypt(const DecryptRequest& r) = 0;

    virtual GenerateRandomOperation generateRandom(uint32_t numOfBytes) = 0;

    // Shared buffer lifecycle
    virtual AllocateSharedBufferOperation allocateSharedBuffer(uint32_t requestedSize) = 0;
    virtual ReleaseSharedBufferOperation releaseSharedBuffer(const std::string& bufferId) = 0;
};

} // namespace firebolt::crypto
```

## Adding V2

```cpp
// include/firebolt/crypto/IFireboltCryptoV2.h
namespace firebolt::crypto {

class IFireboltCryptoV2 : public IFireboltCrypto {
public:
    // Only NEW methods — never change or remove V1 signatures
    virtual SomeNewOperation newCapability(const NewRequest& r) = 0;
};

} // namespace firebolt::crypto
```

Client side:

```cpp
// CryptoClient.h gains (over time):
std::shared_ptr<IFireboltCryptoV2> getCryptoInterfaceV2();
```

Type changes that would break V1 layouts ship in a new suffixed header
(`TypesV2.h`) — `Types.h` is frozen once published.

## Rules

- Never modify or remove a shipped interface method signature or a shipped
  header's type layout — add a `V(N+1)` revision instead.
- `IFireboltCryptoV2` headers may include V1 headers; V1 headers must never
  reference V2 types.
- A consumer including only `IFireboltCrypto.h` gets full V1 functionality.
- New enum values a caller can receive require opt-in (see `ABI.md` rule
  ABI-8); unknown values must be tolerated by receivers.
- Deprecate via documentation/comments first; remove only after the support
  window defined by the project.
