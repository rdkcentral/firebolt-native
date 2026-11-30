# Tasks

## 1. CRTP Inheritance for Object Types

- [x] 1.1 Update `generate_model_types()` function to add `: public FireboltModel<Type>` inheritance to all struct definitions, and verify generated headers compile with the base class
- [x] 1.2 Add `write()` and `read()` method declarations to all object type structs, and verify the method signatures match the FireboltModel base class

## 2. Model Serialization Implementation

- [x] 2.1 Implement `write()` method generation for primitive fields (bool, string, unsigned, double) using `object.set<T>()`, and verify generated write methods compile
- [x] 2.2 Implement `write()` method generation for enum fields with inline `toString()` helper calls, and verify enum values serialize to correct wire format
- [x] 2.3 Implement `write()` method generation for nested object fields by calling their `write()` methods, and verify nested objects serialize correctly
- [x] 2.4 Implement `write()` method generation for array fields using `std::vector<T>`, and verify array fields serialize correctly
- [x] 2.5 Implement `read()` method generation for primitive fields using `object.get<T>()` with `object.has()` checks, and verify generated read methods compile
- [x] 2.6 Implement `read()` method generation for enum fields with inline `fromString()` helper calls, and verify enum values deserialize from wire format
- [x] 2.7 Implement `read()` method generation for nested object fields by calling their `read()` methods, and verify nested objects deserialize correctly
- [x] 2.8 Implement `read()` method generation for array fields using `std::vector<T>`, and verify array fields deserialize correctly
- [x] 2.9 Implement optional field handling in `write()` (skip if `std::nullopt`), and verify optional fields are omitted when not provided
- [x] 2.10 Implement optional field handling in `read()` (check `object.has()` before reading), and verify optional fields deserialize correctly when present

## 3. Enum Serialization Helpers

- [x] 3.1 Implement inline `toString()` helper generation for enums with switch statements mapping enum values to wire strings, and verify helpers generate correct string outputs
- [x] 3.2 Implement inline `fromString()` helper generation for enums with if-else statements mapping wire strings to enum values, and verify helpers parse wire strings correctly
- [x] 3.3 Ensure enum helpers are generated in each model that uses the enum (header-only support), and verify models compile without external dependencies

## 4. Request Model Generation

- [x] 4.1 Implement request model detection logic to analyze method parameter count and types, and verify the logic correctly identifies 0, 1, and 2+ parameter cases
- [x] 4.2 Implement request model generation for 0 parameters (no request model, use `FireboltObject{}`), and verify methods with no params use empty object
- [x] 4.3 Implement request model generation for 1 primitive parameter with `value` field, and verify single-primitive methods use the value pattern
- [x] 4.4 Implement request model generation for 1 complex parameter with named field, and verify single-complex methods use the named field pattern
- [x] 4.5 Implement request model generation for 2+ parameters with all fields, and verify multi-parameter methods include all fields
- [x] 4.6 Add CRTP inheritance and write/read methods to all request models, and verify request models follow the same pattern as response models

## 5. Method Implementation Updates

- [x] 5.1 Update `generate_implementation()` to construct request objects from method parameters for methods with params, and verify implementation methods build request objects correctly
- [x] 5.2 Update method implementations to call `params.write()` on request objects before passing to `m_client.Send()`, and verify JSON-RPC payloads include parameter data
- [x] 5.3 Ensure methods with no parameters continue to use `FireboltObject{}` directly, and verify zero-param methods still work correctly
- [x] 5.4 Update event subscription implementations to use `params` structure for payload type, and verify event callbacks deserialize from params field

## 6. Generator Testing and Validation

- [x] 6.1 Regenerate all 13 module headers with the enhanced generator, and verify all headers compile without errors
- [x] 6.2 Review generated headers for complex cases (AdvertisingId with nested enums, metrics methods with multiple parameters), and verify edge cases are handled correctly
- [x] 6.3 Compare generated headers against the existing Lifecycle.h CRTP pattern, and verify the generated pattern matches the reference implementation
- [x] 6.4 Run existing integration tests with regenerated headers, and verify all tests pass
- [x] 6.5 Add unit tests for the new generator logic (parameter detection, request model generation, enum serialization), and verify unit tests cover the new code paths
