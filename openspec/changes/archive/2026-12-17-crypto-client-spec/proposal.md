# Proposal

## Why

The Firebolt Crypto Client needs a comprehensive API specification that serves as the source of truth for documentation, test generation, and implementation. The crypto.proto defines the protobuf message structure, but there is no formal specification of the C++ API surface that consumers will use. Without this specification, developers lack clear guidance on how to use the crypto client, and test scenarios cannot be systematically generated from the API contract.

## What Changes

- Create a new API specification for the Firebolt Crypto Client
- Define all operations from crypto.proto as C++ API methods:
  - Key management: loadKey, keyExists, unloadKey, flushKeys
  - Key generation: generateKeyPair, generateKey, getKeyInfo
  - Key import/export: importKey, exportKey
  - Cryptographic operations: sign, verify, encrypt, decrypt
  - Random generation: generateRandom
  - Shared buffer management: allocateSharedBuffer, releaseSharedBuffer
- Specify request/response structures as C++ types (not protobuf)
- Define error handling with CryptoError enum
- Document async operation pattern (CryptoOperation with Then/OnError/get)
- Specify versioning approach (versioned interface IFireboltCrypto)
- Define shared buffer management API
- Establish ABI compatibility requirements

## Capabilities

### New Capabilities

- `api/crypto`: Firebolt Crypto Client API specification defining all cryptographic operations, request/response types, error handling, async patterns, shared buffer management, and versioning strategy. This serves as the source of truth for documentation, test generation, and implementation.

### Modified Capabilities

None

## Impact

- New API specification will be created at `openspec/specs/api/crypto/spec.md`
- CryptoClient implementation will follow this specification
- Documentation will be generated from this specification
- Test scenarios will be derived from this specification
- No breaking changes to existing code; this is a new specification
- Complements the `crypto-meta-standards` change which defines implementation patterns
