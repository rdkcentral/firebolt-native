# Proposal

## Why

The Firebolt Crypto Client needs a standardized implementation approach that ensures ABI compatibility, versioning support, and consistent patterns across the codebase. Without clear implementation standards, different developers may adopt conflicting patterns, making future maintenance and versioning difficult. This meta-spec defines the required implementation patterns (Pimpl, shared buffer management, operation pattern, etc.) to ensure all crypto implementations follow the same standards.

## What Changes

- Create a `_meta` specification folder for implementation standards
- Add crypto-specific implementation standards covering:
  - Pimpl pattern for ABI compatibility
  - Shared buffer management (manual + RAII)
  - Operation pattern (base class with typed subclasses)
  - Error handling (enum close to protobuf)
  - Versioning strategy (v1 namespace with interface inheritance)
  - Header organization (Types.h, Errors.h, IFireboltCrypto.h, etc.)
  - Protobuf adapter layer requirements
- Establish these as standards for future crypto-related implementations

## Capabilities

### New Capabilities

- `_meta/crypto`: Implementation standards and patterns for Firebolt Crypto Client, defining required architectural patterns (Pimpl, operation pattern, shared buffer management), versioning strategy, error handling conventions, and header organization to ensure ABI compatibility and consistent implementation across the codebase.

### Modified Capabilities

None

## Impact

- CryptoClient implementation will follow standardized patterns
- Future crypto-related implementations must adhere to these standards
- Documentation and code reviews will reference these meta-specs
- No breaking changes to existing code; this is a new standards document
