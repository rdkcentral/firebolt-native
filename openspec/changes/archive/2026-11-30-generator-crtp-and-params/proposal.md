# Proposal

## Why

The current Python header generator produces incomplete C++ headers: object types lack CRTP inheritance and serialization methods, method parameters are ignored during implementation, and enum serialization is missing. This prevents the FireboltClient from properly constructing JSON-RPC payloads and deserializing responses, making the generated headers non-functional for methods with parameters or complex types.

## What Changes

- Enhance the Python generator to add CRTP inheritance (`FireboltModel<T>`) to all object types (structs)
- Generate `write()` and `read()` methods for all models with proper field serialization
- Generate request models for methods with parameters:
  - Single primitive parameter: create `<Method>Params` with `value` field
  - Single complex parameter: create `<Method>Params` with named field
  - Multiple parameters: create `<Method>Params` with all fields
- Update method implementations to construct request objects from parameters using request models
- Generate inline enum `toString()` and `fromString()` helpers in models that use enums
- Handle event payloads using `params` structure for callback deserialization
- Support optional fields: skip writing if `std::nullopt`, check `object.has()` before reading

## Capabilities

None - this is a generator implementation enhancement. The behavior of generated headers from the application perspective remains the same; the change completes the generator's intended functionality that was partially implemented.

## Impact

Affected systems:
- Generator script: `scripts/generate_headers.py` (Python implementation changes)
- Generated headers: All 13 module headers in `include/firebolt/core/` will be regenerated with complete CRTP models and parameter handling
- No changes to existing manual headers or application-facing APIs
- Generator output remains header-only for standalone compilation
