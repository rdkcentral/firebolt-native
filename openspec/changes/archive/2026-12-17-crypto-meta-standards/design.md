# Design

## Context

The Firebolt Crypto Client currently exists as a stub with minimal implementation. The codebase already has a Secure Core client that demonstrates the pattern of using IFireboltBufferTransport over UDS with Protobuf communication. The crypto.proto defines the complete API surface with operations, request/response types, and error codes. However, no implementation standards exist for how crypto clients should be structured, versioned, or made ABI compatible.

This design defines the architectural patterns and implementation approach for the crypto client based on the requirements captured in the spec. The goal is to establish standards that will be applied to the crypto client implementation and serve as reference for future crypto-related components.

## Goals / Non-Goals

**Goals:**
- Establish Pimpl pattern as the standard for all crypto client implementations to ensure ABI compatibility
- Define versioned namespace structure (`firebolt::crypto::v1`, `firebolt::crypto::v2`, etc.) with interface inheritance
- Specify operation pattern using non-templated base class with typed subclasses for type safety
- Document shared buffer management approach with manual and RAII support
- Define error handling with versioned enum matching protobuf values
- Establish header organization by version with separate headers for types, errors, interface, operations, and shared buffer
- Require protobuf adapter layer to hide protobuf types from public API
- Specify interface retrieval pattern with client lifetime management
- Prohibit dependency on firebolt-common template-based implementations

**Non-Goals:**
- Implement the actual crypto client code (this design is for standards only)
- Define the specific protobuf message structures (already defined in crypto.proto)
- Specify transport layer implementation details (SecureTransport already exists)
- Define testing strategies or test data generation (separate concern)
- Specify performance optimization techniques (implementation detail)

## Decisions

### Decision 1: Pimpl Pattern for ABI Compatibility

**Choice**: Use Pimpl (Pointer to Implementation) pattern where the public class contains only a pointer to a private implementation class.

**Rationale**: 
- Pimpl completely hides implementation details from the public header
- Changes to implementation (adding members, changing types) do not require recompilation of consumer code
- This is the industry-standard approach for ABI-stable C++ libraries
- Matches the requirement that the interface must be "completely ABI compatible"

**Alternatives Considered**:
- Header-only implementation: Rejected because it exposes all implementation details and breaks ABI on any change
- Virtual interface only: Rejected because it doesn't protect the concrete class from ABI changes
- Abstract factory: Considered but Pimpl is simpler and more common for this use case

**Implementation Approach**:
```cpp
// Public header (CryptoClient.h)
class CryptoClient {
public:
    explicit CryptoClient(std::shared_ptr<IFireboltBufferTransport> transport);
    ~CryptoClient();
    std::shared_ptr<v1::IFireboltCrypto> getCryptoInterface();
private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

// Private implementation (CryptoClientImpl.h)
class CryptoClient::Impl {
    // All implementation details here
};
```

### Decision 2: Versioned Namespace with Interface Inheritance

**Choice**: Use versioned namespaces (`firebolt::crypto::v1`, `firebolt::crypto::v2`) with interface classes that inherit from previous versions.

**Rationale**:
- Versioned namespaces allow multiple API versions to coexist
- Interface inheritance ensures backward compatibility - new versions can add methods without breaking existing consumers
- This matches the user's requirement: "If a parameter is updated or a new method is added we will have client.GetCryptoInterfaceV2() IFireboltCryptoV2. V2 will inherit the existing interface V1"
- Allows gradual migration from v1 to v2 without breaking changes

**Alternatives Considered**:
- Single namespace with version suffix on class names: Less clean, doesn't provide namespace-level versioning
- Breaking changes with major version bumps: Rejected because user wants ABI compatibility and gradual evolution
- Feature flags: Too complex for this use case

**Implementation Approach**:
```cpp
namespace firebolt::crypto::v1 {
class IFireboltCrypto {
    // All v1 methods
};
}

namespace firebolt::crypto::v2 {
class IFireboltCryptoV2 : public v1::IFireboltCrypto {
    // New methods added here
};
}
```

### Decision 3: Non-Templated Operation Pattern with Typed Subclasses

**Choice**: Use a non-templated base `CryptoOperation` class with typed subclasses (e.g., `LoadKeyOperation`, `SignOperation`) for each operation type.

**Rationale**:
- User explicitly chose Option A: "Non-templated base + typed subclasses is best suited for reusability"
- Typed subclasses provide compile-time type safety for results
- Base class provides common functionality (Then, OnError, get, isComplete, getError)
- Avoids template complexity while maintaining type safety
- Each subclass can have operation-specific methods if needed

**Alternatives Considered**:
- Template-based operations (like FireboltOperation<T>): Rejected because user wants to avoid templating
- Byte buffer operations: Rejected because it loses type safety and requires caller to deserialize
- Single operation class with variant: Too complex, doesn't provide type safety

**Implementation Approach**:
```cpp
namespace firebolt::crypto::v1 {

class CryptoOperation {
public:
    virtual ~CryptoOperation() = default;
    virtual void Then(std::function<void(const uint8_t* data, size_t size)> callback) = 0;
    virtual void OnError(std::function<void(const CryptoError& error)> callback) = 0;
    virtual bool get(uint8_t* outData, size_t* outSize, uint32_t timeoutMs) = 0;
    virtual bool isComplete() const = 0;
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

} // namespace firebolt::crypto::v1
```

### Decision 4: Shared Buffer Management with Manual and RAII

**Choice**: Expose shared buffer management to callers with both manual `close()` and automatic close via destructor (RAII).

**Rationale**:
- User chose "Both Manual close for apps and also auto-close on destructor"
- Shared memory is required for large data transfers (per HLA requirements) to avoid socket buffering overhead
- Manual close gives callers control over resource lifetime
- RAII ensures resources are released even if caller forgets to close
- This is a common pattern in systems programming

**Alternatives Considered**:
- Manual only: Risk of resource leaks if caller forgets to close
- RAII only: Less control for advanced use cases
- Smart pointer with custom deleter: More complex, less explicit

**Implementation Approach**:
```cpp
namespace firebolt::crypto::v1 {

class SharedBuffer {
public:
    SharedBuffer() = default;
    ~SharedBuffer(); // Auto-close if not already closed
    
    bool open(const std::string& shmName);
    bool map();
    uint8_t* data();
    size_t size();
    void close(); // Manual close
    
    BufferRegion createRegion(uint32_t offset, uint32_t length);
    
private:
    int m_fd = -1;
    uint8_t* m_mappedData = nullptr;
    size_t m_size = 0;
    std::string m_shmName;
    bool m_closed = false;
};

} // namespace firebolt::crypto::v1
```

### Decision 5: Error Handling with Versioned Enum Matching Protobuf

**Choice**: Use a versioned enum class that closely matches protobuf error codes, abstracted from protobuf types.

**Rationale**:
- User chose "Keep it as close as Protobuf"
- Matching protobuf values ensures easy mapping and reduces confusion
- Enum class provides type safety in C++
- Versioned namespace allows error codes to evolve independently
- Provides string representation for debugging

**Alternatives Considered**:
- Custom error codes: Rejected because user wants to stay close to protobuf
- Exception-based: Rejected because crypto operations are async
- Error code return values: Less type-safe than enum class

**Implementation Approach**:
```cpp
namespace firebolt::crypto::v1 {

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

} // namespace firebolt::crypto::v1
```

### Decision 6: Header Organization by Version

**Choice**: Organize headers by version in dedicated directories with separate headers for types, errors, interface, operations, and shared buffer.

**Rationale**:
- User chose "We can keep the types.h based on version and then add it to headers for interfaces"
- Clear separation of concerns makes it easy to find and maintain code
- Versioned directories allow multiple API versions to coexist
- Separate headers allow consumers to include only what they need
- Follows C++ best practices for library organization

**Alternatives Considered**:
- Single header per version: Too large, harder to maintain
- Flat structure without versioning: Doesn't support multiple versions
- Namespace-only organization: Doesn't provide file-level separation

**Implementation Approach**:
```
include/firebolt/crypto/
├── CryptoClient.h              // Main client (Pimpl)
└── v1/
    ├── Types.h                // Struct definitions
    ├── Errors.h               // CryptoError enum
    ├── IFireboltCrypto.h      // Version 1 interface
    ├── CryptoOperation.h      // Operation base and subclasses
    └── SharedBuffer.h          // Shared buffer management
```

### Decision 7: Protobuf Adapter Layer

**Choice**: Include an adapter layer that converts between public C++ types and protobuf types transparently.

**Rationale**:
- User mentioned "adapters to reuse from Protobuf"
- Hides protobuf implementation details from public API
- Allows protobuf schema to evolve without breaking public API
- Enables versioning of public types independently of protobuf
- Follows the pattern used in Secure Core client (EnvelopeWrapper)

**Alternatives Considered**:
- Expose protobuf types directly: Rejected because it couples public API to protobuf
- Manual conversion in each method: Too repetitive and error-prone
- Code generation: User said "no expectations to use Python based generators"

**Implementation Approach**:
```cpp
namespace firebolt::crypto::v1 {

// Adapter functions (internal, not exposed in public API)
namespace adapter {
    LoadKeyRequestProto toProto(const LoadKeyRequest& request);
    LoadKeyResult fromProto(const LoadKeyResponseProto& response);
    // ... similar for all operations
}

} // namespace firebolt::crypto::v1
```

### Decision 8: Interface Retrieval with Client Lifetime

**Choice**: Provide `getCryptoInterface()` methods that return `std::shared_ptr` to versioned interfaces, with interfaces becoming invalid when client is destroyed.

**Rationale**:
- User asked "Would sharePointer help with caching for multiple callers?" and chose shared_ptr
- Shared_ptr allows multiple callers to share the same interface instance
- Interface becomes invalid on client destruction to prevent use-after-free
- Caching avoids creating multiple interface instances

**Alternatives Considered**:
- Raw pointer: Unsafe, doesn't indicate ownership
- unique_ptr: Doesn't allow sharing between callers
- No caching: Creates multiple instances, inefficient
- Interface outlives client: Unsafe, could cause crashes

**Implementation Approach**:
```cpp
namespace firebolt::crypto {

class CryptoClient {
public:
    explicit CryptoClient(std::shared_ptr<IFireboltBufferTransport> transport);
    ~CryptoClient();
    
    std::shared_ptr<v1::IFireboltCrypto> getCryptoInterface();
    // Future: std::shared_ptr<v2::IFireboltCryptoV2> getCryptoInterfaceV2();
    
private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
    std::weak_ptr<v1::IFireboltCrypto> m_v1Interface; // Weak ref, invalidates on client destroy
};

} // namespace firebolt::crypto
```

### Decision 9: No Dependency on firebolt-common Templates

**Choice**: Crypto client SHALL NOT depend on firebolt-common template-based or header-only implementations.

**Rationale**:
- User chose "Option A seems most flexible" for avoiding firebolt-common
- User said "Firebolt common uses templates and header only implementations we do not want to use those dependencies"
- Crypto client should be self-contained and not coupled to firebolt-common
- Provides flexibility for different use cases

**Alternatives Considered**:
- Use firebolt-common: Rejected because user explicitly doesn't want this dependency
- Copy firebolt-common patterns: Doesn't solve the dependency issue
- Create new common library: Out of scope for this change

**Implementation Approach**:
- Crypto client provides its own operation base class
- Crypto client provides its own async handling
- No includes of firebolt-common headers
- No linking against firebolt-common library

## Risks / Trade-offs

### Risk 1: ABI Compatibility Complexity
**Risk**: Maintaining ABI compatibility across versions is complex and error-prone. Changes to implementation can inadvertently break ABI.
**Mitigation**: 
- Strict adherence to Pimpl pattern
- Code review checklist for ABI compatibility
- ABI testing tools (e.g., abi-compliance-checker)
- Clear documentation of what constitutes ABI-breaking changes

### Risk 2: Versioning Overhead
**Risk**: Maintaining multiple versions (v1, v2, etc.) increases maintenance burden and code size.
**Mitigation**:
- Interface inheritance minimizes code duplication
- Clear deprecation policy for old versions
- Version support timeline documented
- Automated testing for each version

### Risk 3: Operation Pattern Verbosity
**Risk**: Typed subclasses for each operation may lead to many classes and boilerplate code.
**Mitigation**:
- Base class provides most functionality
- Subclasses are thin wrappers around base
- Code generation tools can be used if needed (but not Python-based per user requirement)
- Accept some verbosity for type safety benefits

### Risk 4: Shared Buffer Complexity
**Risk**: Shared buffer management adds complexity for callers who may not need it.
**Mitigation**:
- Shared buffer is optional - only used for large data
- Simple API (open, map, data, close)
- RAII ensures cleanup even if caller forgets
- Documentation with examples

### Risk 5: Protobuf Adapter Maintenance
**Risk**: Adapter layer must be maintained whenever protobuf schema changes.
**Mitigation**:
- Adapter is centralized in one place
- Protobuf schema changes are infrequent
- Adapter tests verify conversion correctness
- Versioning allows schema evolution

### Risk 6: Interface Lifetime Management
**Risk**: Interfaces becoming invalid on client destruction may surprise callers who expect them to outlive the client.
**Mitigation**:
- Clear documentation of lifetime requirements
- Weak_ptr pattern prevents use-after-free
- Error messages when using invalid interface
- Examples show correct usage pattern

## Migration Plan

This change is a standards definition, not an implementation. There is no migration required for existing code. When the crypto client is implemented:

1. **Phase 1**: Implement v1 interface following these standards
2. **Phase 2**: Add v2 interface when new features are needed (inherits from v1)
3. **Phase 3**: Deprecate v1 after sufficient migration period
4. **Phase 4**: Remove v1 when no longer supported

Rollback strategy: Since this is a standards document, rollback means reverting to previous standards or not adopting them. No runtime rollback needed.

## Open Questions

None - all design decisions have been made based on user requirements and codebase analysis.
