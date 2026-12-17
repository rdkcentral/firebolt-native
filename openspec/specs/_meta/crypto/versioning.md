# Versioned Namespace and Interface Inheritance

**Requirement**: *Versioned Namespace and Interface Inheritance* — public API
lives in `firebolt::crypto::vN`; each new version's interface inherits the
previous one.

## Why

Crypto is a long-lived API surface. Parameters will be added, methods
deprecated, behavior extended. Versioned namespaces let `v1` and `v2` coexist
in one binary; interface inheritance lets `v2` extend `v1` without breaking
existing consumers — the standard C++ ABI-evolution pattern for this SDK.

## Layout

```
include/firebolt/crypto/
├── CryptoClient.h                  # top-level client (Pimpl)
└── v1/
    ├── Types.h                     # request/response structs, enums-as-types
    ├── Errors.h                    # CryptoError
    ├── IFireboltCrypto.h           # v1 interface
    ├── CryptoOperation.h           # operation base + typed subclasses
    └── SharedBuffer.h              # shared memory handle
└── v2/                             # added when needed
    ├── Types.h
    ├── IFireboltCryptoV2.h         # inherits v1::IFireboltCrypto
    └── ...
```

## v1 Interface

```cpp
// include/firebolt/crypto/v1/IFireboltCrypto.h
namespace firebolt::crypto::v1 {

class IFireboltCrypto {
public:
    virtual ~IFireboltCrypto() = default;

    // Key management
    virtual LoadKeyOperation     loadKey(const LoadKeyRequest& r) = 0;
    virtual KeyExistsOperation   keyExists(const KeyExistsRequest& r) = 0;
    virtual UnloadKeyOperation   unloadKey(uint32_t key_id) = 0;
    virtual FlushKeysOperation   flushKeys() = 0;

    // Key generation / derivation
    virtual GenerateKeyPairOperation  generateKeyPair(const GenerateKeyPairRequest& r) = 0;
    virtual DeriveSessionKeysOperation deriveSessionKeys(const DeriveSessionKeysRequest& r) = 0;
    virtual GenerateKeyOperation      generateKey(const GenerateKeyRequest& r) = 0;
    virtual GetKeyInfoOperation       getKeyInfo(uint32_t key_id) = 0;

    // Import / export
    virtual ImportKeyOperation  importKey(const ImportKeyRequest& r) = 0;
    virtual ExportKeyOperation  exportKey(uint32_t key_id, std::optional<ImportExportType> type) = 0;

    // Crypto operations (SharedBuffer + offset/length params)
    virtual SignOperation     sign(const SignRequest& r) = 0;
    virtual VerifyOperation   verify(const VerifyRequest& r) = 0;
    virtual EncryptOperation  encrypt(const EncryptRequest& r) = 0;
    virtual DecryptOperation  decrypt(const DecryptRequest& r) = 0;

    virtual GenerateRandomOperation generateRandom(uint32_t num_of_bytes) = 0;

    // Shared buffer lifecycle
    virtual AllocateSharedBufferOperation allocateSharedBuffer(uint32_t requested_size) = 0;
    virtual ReleaseSharedBufferOperation releaseSharedBuffer(const std::string& buffer_id) = 0;
};

} // namespace firebolt::crypto::v1
```

## Adding v2

```cpp
// include/firebolt/crypto/v2/IFireboltCryptoV2.h
namespace firebolt::crypto::v2 {

class IFireboltCryptoV2 : public v1::IFireboltCrypto {
public:
    // Only NEW methods — never change or remove v1 signatures
    virtual SomeNewOperation newCapability(const NewRequest& r) = 0;
};

} // namespace firebolt::crypto::v2
```

Client side:

```cpp
// CryptoClient.h gains (over time):
std::shared_ptr<v2::IFireboltCryptoV2> getCryptoInterfaceV2();
```

## Rules

- Never modify or remove a shipped `vN` method signature — add `vN+1` instead.
- `v2` headers may include `v1` headers; `v1` must never include `v2`.
- A consumer including only `v1/IFireboltCrypto.h` gets full v1 functionality.
- Deprecate via documentation/comments first; remove only after the support
  window defined by the project.
