# Tasks

## 1. API Specification

- [x] 1.1 Create `openspec/specs/api/crypto/spec.md` with YAML frontmatter format matching existing API specs (module, version, platform, stability, description, actions, types) and verify all crypto.proto operations are documented
- [x] 1.2 Add all action definitions (loadKey, keyExists, unloadKey, flushKeys, generateKeyPair, generateKey, getKeyInfo, importKey, exportKey, generateRandom, sign, verify, encrypt, decrypt, allocateSharedBuffer, releaseSharedBuffer) with params, results, and examples, and verify each matches crypto.proto structure
- [x] 1.3 Add all type definitions (ProvisionType, SignatureAlgorithm, DigestAlgorithm, KeyPairAlgorithm, KeyType, KeyUsage, KeyAlgorithm, GenerateKeyAlgorithm, ImportExportType, CipherAlgorithm, SharedBuffer, CryptoError) with enum values and object properties, and verify values match crypto.proto / API spec doc
- [x] 1.4 Validate spec.md format matches existing API specs (YAML frontmatter, proper indentation, complete examples) and verify with `openspec validate`

## 2. Header Structure and Types

- [x] 2.1 Create directory structure `include/firebolt/crypto/v1/` and verify directories exist
- [x] 2.2 Create `Types.h` with all request/response structs (LoadKeyRequest, SignRequest, etc.) using camelCase API names from spec (keyName, keyParam, peerPublicKeyId, numOfBytes, inputDataOffset/Length, SharedBuffer param) and verify adapter maps them to proto snake_case fields
- [x] 2.3 Create `Errors.h` with CryptoError enum and toString() function, verify error codes match crypto.proto values and pass through unchanged
- [x] 2.4 Create internal `BufferRegion` struct (offset/length) for adapter use only — not exposed in public API — and verify fields match proto BufferRegion
- [x] 2.5 Create enum definitions (ProvisionType, SignatureAlgorithm, DigestAlgorithm, KeyPairAlgorithm, KeyType, KeyUsage, KeyAlgorithm, GenerateKeyAlgorithm, ImportExportType, CipherAlgorithm) in Types.h and verify values match crypto.proto
- [x] 2.6 Document the header versioning convention: `Types.h` is frozen for v1 — breaking request/response struct changes ship in a new suffixed header `TypesV2.h` — and record the convention in design.md

## 3. Operation Pattern Implementation

- [x] 3.1 Create `CryptoOperation.h` with base class (Then, OnError, get, isComplete, getError) and verify interface matches spec
- [x] 3.2 Create typed operation subclasses for all operations (LoadKeyOperation, SignOperation, etc.) and verify each has typed Then() callback
- [x] 3.3 Implement operation result storage and completion mechanism in CryptoOperation.cpp and verify async callbacks work
- [x] 3.4 Add unit tests for operation pattern (success, error, timeout) and verify tests pass

## 4. Shared Buffer Management

- [x] 4.1 Create `SharedBuffer.h` with SharedBuffer class (open, map, data, size, bufferId, name, close, destructor) and verify interface matches spec
- [x] 4.2 Implement SharedBuffer.cpp with POSIX shared memory operations (shm_open, mmap, munmap, shm_unlink) and verify manual close works
- [x] 4.3 Implement RAII auto-close in SharedBuffer destructor and verify resources are released on destruction
- [x] 4.4 Add unit tests for SharedBuffer (open, map, close, auto-close) and verify tests pass
- [x] 4.5 Verify `bufferId()`/`name()` accessors return the proto buffer_id and POSIX shm name so the adapter can fill proto fields, and verify accessors work after map()

## 5. Protobuf Adapter Layer

- [x] 5.1 Create `Adapter.h` with conversion functions for all request types (toProto) and verify conversions match crypto.proto
- [x] 5.2 Create conversion functions for all response types (fromProto) and verify conversions match crypto.proto
- [x] 5.3 Create error conversion functions (CryptoError <-> CryptoErrorProto) and verify error mapping is correct
- [x] 5.4 Add unit tests for adapter functions (request/response/error conversions) and verify tests pass
- [x] 5.5 Test adapter with sample protobuf messages and verify round-trip conversion works

## 6. Interface Definition

- [x] 6.1 Create `IFireboltCrypto.h` with v1 interface containing all operation methods and verify all methods from spec are present
- [x] 6.2 Define operation return types for each interface method (LoadKeyOperation, SignOperation, etc.) and verify types match operation subclasses
- [x] 6.3 Add documentation comments to interface methods explaining parameters and return values and verify documentation is clear

## 7. CryptoClient Implementation (Pimpl)

- [x] 7.1 Update `CryptoClient.h` to use Pimpl pattern (forward declare Impl, unique_ptr member) and verify public header has no implementation details
- [x] 7.2 Create `CryptoClientImpl.h` with implementation class containing transport, interface instance, and operation state and verify all members are private
- [x] 7.3 Implement `CryptoClient.cpp` constructor/destructor with Pimpl initialization and cleanup and verify resource management is correct
- [x] 7.4 Implement `getCryptoInterface()` method with caching and weak_ptr lifetime management and verify interface becomes invalid on client destruction
- [x] 7.5 Add unit tests for CryptoClient (construction, interface retrieval, destruction) and verify tests pass

## 8. Operation Implementation

- [x] 8.1 Implement key management operations (loadKey, keyExists, unloadKey, flushKeys) in CryptoClientImpl and verify protobuf serialization works
- [x] 8.2 Implement key generation and derivation operations (generateKeyPair, deriveSessionKeys, generateKey, getKeyInfo) in CryptoClientImpl and verify protobuf serialization works
- [x] 8.3 Implement key import/export operations (importKey, exportKey) in CryptoClientImpl and verify protobuf serialization works
- [x] 8.4 Implement cryptographic operations (sign, verify, encrypt, decrypt) in CryptoClientImpl and verify protobuf serialization works
- [x] 8.5 Implement random generation operation (generateRandom) in CryptoClientImpl and verify protobuf serialization works
- [x] 8.6 Implement shared buffer operations (allocateSharedBuffer, releaseSharedBuffer) in CryptoClientImpl and verify protobuf serialization works

## 9. Integration and Testing

- [x] 9.1 Create integration test that uses CryptoClient with mock transport and verify all operations can be called
- [x] 9.2 Test async operation pattern (Then callback, OnError callback, get with timeout) and verify all patterns work correctly
- [x] 9.3 Test shared buffer workflow (allocate, open, map, use, close, release) and verify end-to-end flow works
- [x] 9.4 Test error handling (invalid parameters, operation failed, etc.) and verify error codes are returned correctly
- [x] 9.5 Test interface lifetime (interface invalid after client destruction) and verify no use-after-free occurs

## 10. Documentation

- [x] 10.1 Create API documentation (Doxygen or similar) for all public headers and verify documentation covers all methods and types
- [x] 10.2 Create usage examples showing common operations (load key, sign, encrypt, etc.) and verify examples compile conceptually
- [x] 10.3 Document shared buffer usage with examples and verify examples show correct open/map/close pattern
- [x] 10.4 Document async vs sync usage patterns and verify documentation explains when to use each
- [x] 10.5 Update README or main documentation to reference crypto API spec and verify link is correct

## 11. Build System Integration

- [x] 11.1 Update CMakeLists.txt to include new crypto client source files and verify build succeeds
- [x] 11.2 Add crypto client library target with proper include directories and verify compilation works
- [x] 11.3 Add unit tests to build system and verify tests run successfully
- [x] 11.4 Add integration tests to build system and verify tests run successfully
- [x] 11.5 Verify no dependencies on firebolt-common are introduced and verify build is self-contained
- [x] 11.6 Set VERSION/SOVERSION on `firebolt-crypto-client` (SOVERSION tracks the crypto API ABI version, starting at 1 for the v1 interface) and verify the produced library carries the versioned soname

## Workflow follow-up

- Archive the change after the crypto client API is implemented and tested.
- Verify the archived spec is accessible at `openspec/specs/api/crypto/spec.md`.
- Update any dependent documentation or examples.
