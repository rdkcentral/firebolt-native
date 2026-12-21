# Design

## Context

The crypto.proto file defines the complete protobuf message structure for crypto operations, but there is no formal C++ API specification. The existing CryptoClient is a stub with minimal implementation. The `crypto-meta-standards` change defines implementation patterns (Pimpl, operation pattern, shared buffer management, etc.) that this API specification must follow.

This design explains how to implement the crypto client API based on the specification, referencing the meta-standards for implementation patterns.

## Goals / Non-Goals

**Goals:**
- Define the C++ API surface for all crypto operations from crypto.proto
- Specify request/response types as C++ structs (not protobuf)
- Define async operation pattern with typed subclasses
- Specify shared buffer management API
- Define error handling with versioned enum
- Establish versioning strategy (versioned interface accessors)
- Ensure ABI compatibility through Pimpl pattern
- Provide clear mapping from protobuf to C++ types

**Non-Goals:**
- Implement the actual crypto client code (this is specification only)
- Define protobuf message structures (already in crypto.proto)
- Specify transport layer implementation (SecureTransport exists)
- Define testing strategies (separate concern)
- Specify performance optimizations (implementation detail)

## Decisions

### Decision 1: API Surface Design

**Choice**: Define the baseline interface `IFireboltCrypto` in namespace `firebolt::crypto` with all operations as virtual methods returning operation objects.

**Rationale**:
- Interface-based design allows for multiple implementations and testing
- V1 is the implicit baseline in the flat namespace; future versions use suffixed names (e.g., `IFireboltCryptoV2`) and `getCryptoInterfaceVN()` accessors
- Type/header versioning follows the same suffix rule: `Types.h` is frozen for v1; breaking request/response struct changes ship in a new suffixed header `TypesV2.h` rather than mutating v1 layouts
- Virtual methods enable polymorphism and mocking
- Matches the meta-standards requirement for versioned interface access

**Alternatives Considered**:
- Concrete class only: Less flexible, harder to test
- Free functions: Doesn't support stateful operations or versioning
- Template-based: Rejected per meta-standards (avoid templating)

**Implementation Approach**:
```cpp
namespace firebolt::crypto {

class IFireboltCrypto {
public:
    virtual ~IFireboltCrypto() = default;
    
    // Key management
    virtual LoadKeyOperation loadKey(const LoadKeyRequest& request) = 0;
    virtual KeyExistsOperation keyExists(const KeyExistsRequest& request) = 0;
    virtual UnloadKeyOperation unloadKey(uint32_t key_id) = 0;
    virtual FlushKeysOperation flushKeys() = 0;
    
    // Key generation
    virtual GenerateKeyPairOperation generateKeyPair(const GenerateKeyPairRequest& request) = 0;
    virtual DeriveSessionKeysOperation deriveSessionKeys(const DeriveSessionKeysRequest& request) = 0;
    virtual GenerateKeyOperation generateKey(const GenerateKeyRequest& request) = 0;
    virtual GetKeyInfoOperation getKeyInfo(uint32_t key_id) = 0;
    
    // Key import/export
    virtual ImportKeyOperation importKey(const ImportKeyRequest& request) = 0;
    virtual ExportKeyOperation exportKey(uint32_t key_id, ImportExportType type) = 0;
    
    // Cryptographic operations
    virtual SignOperation sign(const SignRequest& request) = 0;
    virtual VerifyOperation verify(const VerifyRequest& request) = 0;
    virtual EncryptOperation encrypt(const EncryptRequest& request) = 0;
    virtual DecryptOperation decrypt(const DecryptRequest& request) = 0;
    
    // Random
    virtual GenerateRandomOperation generateRandom(uint32_t num_bytes) = 0;
    
    // Shared buffer
    virtual AllocateSharedBufferOperation allocateSharedBuffer(uint32_t size) = 0;
    virtual ReleaseSharedBufferOperation releaseSharedBuffer(const std::string& buffer_id) = 0;
};

} // namespace firebolt::crypto
```

### Decision 2: Request/Response Type Mapping

**Choice**: Define C++ structs for all request and response types, with field names converted to C++ conventions (camelCase) and types mapped from protobuf to C++ equivalents.

**Rationale**:
- C++ structs provide type safety and are more idiomatic than protobuf types
- Field name conversion improves readability
- Type mapping ensures compatibility (e.g., protobuf bytes → std::vector<uint8_t>)
- Adapter layer handles conversion transparently

**Alternatives Considered**:
- Use protobuf types directly: Couples API to protobuf, less C++-idiomatic
- Use variant types: Too complex, loses type safety
- Use JSON: Less type-safe, requires serialization

**Implementation Approach**:
```cpp
namespace firebolt::crypto {

// Request types (C++ API names; adapter maps to proto snake_case fields)
struct LoadKeyRequest {
    std::string key_name;                    // proto: locator
    std::optional<ProvisionType> provision_type;
};

struct SignRequest {
    SharedBuffer buffer;                     // adapter extracts proto buffer_id
    SignatureAlgorithm algorithm;
    uint32_t key_id;
    DigestAlgorithm digest_algorithm;
    uint32_t input_data_offset;
    uint32_t input_data_length;
};

// Response types
struct LoadKeyResult {
    uint32_t key_id;
};

struct SignResult {
    uint32_t output_data_offset;
    uint32_t output_data_length;
};

} // namespace firebolt::crypto
```

### Decision 3: Operation Pattern Implementation

**Choice**: Implement non-templated base `CryptoOperation` class with typed subclasses for each operation, following the meta-standards pattern.

**Rationale**:
- Matches meta-standards requirement for operation pattern
- Provides type safety through typed subclasses
- Base class provides common functionality (Then, OnError, get)
- Avoids template complexity

**Alternatives Considered**:
- Template-based operations: Rejected per meta-standards
- Single operation class with variant: Loses type safety
- Callback-only: Doesn't support sync waiting

**Implementation Approach**:
```cpp
namespace firebolt::crypto {

class CryptoOperation {
public:
    virtual ~CryptoOperation() = default;
    
    // Async callback for success
    virtual void Then(std::function<void(const uint8_t* data, size_t size)> callback) = 0;
    
    // Async callback for error
    virtual void OnError(std::function<void(const CryptoError& error)> callback) = 0;
    
    // Sync wait with timeout
    virtual bool get(uint8_t* outData, size_t* outSize, uint32_t timeoutMs) = 0;
    
    // Check if complete
    virtual bool isComplete() const = 0;
    
    // Get error if any
    virtual std::optional<CryptoError> getError() const = 0;
};

class LoadKeyOperation : public CryptoOperation {
public:
    void Then(std::function<void(const LoadKeyResult& result)> callback);
    // Inherits OnError, get, isComplete, getError
};

class SignOperation : public CryptoOperation {
public:
    void Then(std::function<void(const SignResult& result)> callback);
    // Inherits OnError, get, isComplete, getError
};

} // namespace firebolt::crypto
```

### Decision 4: Shared Buffer Management API

**Choice**: Expose `SharedBuffer` class for shared memory management; crypto operations take the `SharedBuffer` object plus flat offset/length parameters. `BufferRegion` remains an internal adapter type only (maps to proto `BufferRegion`).

**Rationale**:
- Matches meta-standards requirement for shared buffer management
- SharedBuffer provides RAII safety with manual close option
- Caller already holds the SharedBuffer from allocateSharedBuffer, so passing the object (which carries buffer_id internally) is sufficient — no separate bufferId param needed
- Flat offset/length params match the API specification document; adapter packs them into proto BufferRegion
- Required for large data transfers to avoid socket buffering

**Alternatives Considered**:
- Hide shared buffer entirely: Callers need control for large data
- Manual only: Risk of resource leaks
- RAII only: Less control for advanced use cases
- bufferId string param on ops: redundant — caller already holds SharedBuffer

**Implementation Approach**:
```cpp
namespace firebolt::crypto {

// Internal adapter type (not exposed in public API)
struct BufferRegion {
    uint32_t offset;
    uint32_t length;
};

class SharedBuffer {
public:
    SharedBuffer() = default;
    ~SharedBuffer(); // Auto-close if not closed
    
    bool open(const std::string& shmName);
    bool map();
    uint8_t* data();
    size_t size();
    const std::string& bufferId() const;  // proto buffer_id
    const std::string& name() const;      // POSIX shm name
    void close(); // Manual close
    
private:
    int m_fd = -1;
    uint8_t* m_mappedData = nullptr;
    size_t m_size = 0;
    std::string m_bufferId;
    std::string m_shmName;
    bool m_closed = false;
};

} // namespace firebolt::crypto
```

### Decision 5: Error Handling

**Choice**: Define `CryptoError` enum class matching protobuf values, with string representation function.

**Rationale**:
- Matches meta-standards requirement for error handling
- Enum class provides type safety
- Matching protobuf values simplifies adapter layer
- String representation aids debugging

**Alternatives Considered**:
- Custom error codes: More work, doesn't match protobuf
- Exception-based: Doesn't work well with async operations
- Error code return values: Less type-safe

**Implementation Approach**:
```cpp
namespace firebolt::crypto {

enum class CryptoError : int32_t {
    NONE = 0,
    AUTHENTICATION_FAILED = 1,
    INVALID_PARAMETERS = 2,
    OPERATION_FAILED = 3,
    LOCATOR_NOT_AVAILABLE = 4,
    INVALID_KEY_NAME = 5,
    INVALID_KEY_TYPE = 6,
    INVALID_KEY_ID = 7,
    INVALID_SESSION_STATE = 8,
    INVALID_INIT_DATA = 9,
    OVERSIZED_INPUT_DATA = 10,
    BUFFER_OVERFLOW = 11,
    KEY_PROVISION_ERROR = 12,
    SEALED_KEY_EXPORT_ERROR = 13
};

const char* toString(CryptoError error);

} // namespace firebolt::crypto
```

### Decision 6: Protobuf Adapter Layer

**Choice**: Implement internal adapter functions that convert between C++ types and protobuf types transparently.

**Rationale**:
- Matches meta-standards requirement for protobuf adapter
- Hides protobuf details from public API
- Allows protobuf schema evolution without breaking public API
- Centralizes conversion logic

**Alternatives Considered**:
- Expose protobuf types: Couples API to protobuf
- Manual conversion in each method: Repetitive and error-prone
- Code generation: User said no Python-based generators

**Implementation Approach**:
```cpp
namespace firebolt::crypto {
namespace adapter {
    // Request conversions
    LoadKeyRequestProto toProto(const LoadKeyRequest& request);
    SignRequestProto toProto(const SignRequest& request);
    // ... similar for all requests
    
    // Response conversions
    LoadKeyResult fromProto(const LoadKeyResponseProto& response);
    SignResult fromProto(const SignResponseProto& response);
    // ... similar for all responses
    
    // Error conversions
    CryptoError fromProto(const CryptoErrorProto& error);
    CryptoErrorProto toProto(const CryptoError& error);
}
} // namespace firebolt::crypto
```

### Decision 7: Interface Retrieval and Lifetime

**Choice**: CryptoClient provides `getCryptoInterfaceV1()` returning `std::shared_ptr<IFireboltCrypto>` (future versions get `getCryptoInterfaceV2()`, etc.), with interface becoming invalid on client destruction.

**Rationale**:
- Matches meta-standards requirement for interface retrieval
- Shared_ptr allows caching and sharing
- Weak_ptr ensures interface doesn't outlive client
- Prevents use-after-free

**Alternatives Considered**:
- Raw pointer: Unsafe
- unique_ptr: Doesn't allow sharing
- No caching: Inefficient
- Interface outlives client: Unsafe

**Implementation Approach**:
```cpp
namespace firebolt::crypto {

class CryptoClient {
public:
    explicit CryptoClient(std::shared_ptr<IFireboltBufferTransport> transport);
    ~CryptoClient();
    
    std::shared_ptr<IFireboltCrypto> getCryptoInterfaceV1();
    
private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace firebolt::crypto
```

### Decision 8: ABI Versioning

**Choice**: `firebolt-crypto-client` is built with hidden symbol visibility; only `FIREBOLT_CRYPTO_API`-annotated public headers form the exported ABI. The library sets `VERSION`/`SOVERSION` where `SOVERSION` tracks the crypto API ABI version (1 for the v1 interface).

**Rationale**:
- Hidden visibility prevents internal symbols (adapter, impl classes, template internals) from becoming de-facto ABI surface
- `SOVERSION` lets the dynamic linker enforce ABI compatibility at load time
- Matches the versioned-interface strategy: a v2 API bumps SOVERSION and ships alongside v1

**Alternatives Considered**:
- Default visibility: leaks internals, no enforcement of the public-header contract
- Version script instead of attribute annotations: harder to keep in sync with headers across platforms

### Decision 9: RPC Envelope and Response Correlation

**Choice**: `CryptoRequest`/`CryptoResponse` payloads travel inside the shared `RpcRequest`/`RpcResponse` envelope (`service = RPC_SERVICE_CRYPTO`, `schema_version = EYIL_RPC_SCHEMA_VERSION`), matching `eyil-secure-gateway/apis/proto/rpc.proto`. Responses are matched to pending operations FIFO; `dispatch()` serializes the (enqueue, send) pair with a recursive mutex.

**Rationale**:
- `client_send_request()` (behind `SecureTransport`) parses input as `RpcRequest` and rejects `service == UNSPECIFIED`; the gateway requires `request_id != 0`, `schema_version == 1`, `service == RPC_SERVICE_CRYPTO`, and dispatches `payload` to `CryptoServiceAdapter`. Bare `CryptoRequest` bytes are not wire-compatible.
- `RpcResponse.request_id` cannot be used for client-side correlation: `client_send_request()` replaces `request_id`/`schema_version` with clientlib-internal values, so the echoed id cannot be mapped back to an operation.
- `SecureTransport::send()` is synchronous — the response callback runs inside `send()` on the sending thread — so serializing (enqueue, send) keeps pending-queue order equal to wire order. The mutex is recursive because user `Then` callbacks may issue further operations re-entrantly.
- Non-OK `RpcStatus` maps to `CRYPTO_ERROR_INVALID_PARAMETERS` (INVALID_REQUEST/MALFORMED_REQUEST) or `CRYPTO_ERROR_OPERATION_FAILED` (all others); crypto-level errors still arrive as `RPC_STATUS_OK` + `CryptoResponse.error`.

**Alternatives Considered**:
- Correlate by `RpcResponse.request_id`: impossible over `client_send_request()` (ids are clientlib-owned); only works on transports that pass bytes verbatim
- Async transport API returning the response directly: `IFireboltBufferTransport` is callback-based; changing it is out of scope

## Risks / Trade-offs

### Risk 1: API Surface Complexity
**Risk**: The API has many operations (17 total), which may be overwhelming for users.
**Mitigation**: 
- Group operations by category (key management, crypto operations, etc.)
- Provide clear documentation and examples
- Consider convenience methods for common use cases

### Risk 2: Type Mapping Complexity
**Risk**: Mapping between protobuf types and C++ types may be error-prone.
**Mitigation**:
- Centralize all conversions in adapter layer
- Write comprehensive unit tests for adapter functions
- Use strong typing to catch errors at compile time

### Risk 3: Async Operation Complexity
**Risk**: Implementing async operations with typed subclasses adds complexity.
**Mitigation**:
- Base class provides most functionality
- Subclasses are thin wrappers
- Clear documentation of async patterns
- Provide sync alternative via get() method

### Risk 4: Shared Buffer Security
**Risk**: Shared memory buffers may be accessed by unauthorized processes.
**Mitigation**:
- Use secure file permissions on shared memory
- Validate buffer_id before operations
- Document security requirements
- Consider encryption for sensitive data in buffers

### Risk 5: Versioning Maintenance
**Risk**: Maintaining multiple API versions increases maintenance burden.
**Mitigation**:
- Interface inheritance minimizes code duplication
- Clear deprecation policy
- Automated testing for each version
- Document version support timeline

## Migration Plan

This is a new API specification. When implemented:

1. **Phase 1**: Implement v1 interface following this specification and meta-standards
2. **Phase 2**: Add a v2 interface when new features are needed (suffixed `IFireboltCryptoV2`, may extend `IFireboltCrypto`)
3. **Phase 3**: Deprecate v1 after migration period
4. **Phase 4**: Remove v1 when no longer supported

No migration required for existing code as this is a new specification.

## Open Questions

None - all design decisions have been made based on the specification requirements and meta-standards.
