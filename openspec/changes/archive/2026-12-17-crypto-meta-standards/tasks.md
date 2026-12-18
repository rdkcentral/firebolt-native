# Tasks

## 1. Create Meta-Spec Directory Structure

- [x] 1.1 Create `_meta` directory under `openspec/specs/` if it doesn't exist and verify directory structure is correct
- [x] 1.2 Create `crypto` subdirectory under `openspec/specs/_meta/` and verify path is correct

## 2. Create Crypto Meta-Spec

- [x] 2.1 Create `spec.md` file at `openspec/specs/_meta/crypto/spec.md` with Purpose section and copy the ADDED Requirements from the change spec delta, then verify all 9 requirements are present
- [x] 2.2 Add scenarios for each requirement ensuring each scenario has WHEN/THEN format and 4 hashtags, then verify scenario format is correct
- [x] 2.3 Validate that each requirement description is under 500 characters and verify with `openspec validate --strict`

## 3. Create Implementation Standards Documentation

- [x] 3.1 Create `README.md` in `openspec/specs/_meta/crypto/` explaining the purpose of the meta-spec and how it should be used, then verify documentation is clear and complete
- [x] 3.2 Add examples section to README showing how to apply each standard (Pimpl, operation pattern, shared buffer, etc.), then verify examples are accurate and follow the standards
- [x] 3.3 Create checklist document for code reviews covering all standards, then verify checklist covers all requirements from the spec

## 4. Add Reference Documentation

- [x] 4.1 Create `patterns.md` documenting the Pimpl pattern with code examples, then verify examples compile conceptually and follow C++ best practices
- [x] 4.2 Create `operations.md` documenting the operation pattern with base class and typed subclass examples, then verify examples show correct usage of Then, OnError, and get methods
- [x] 4.3 Create `shared-buffer.md` documenting shared buffer management with manual and RAII examples, then verify examples show correct open, map, data, and close usage
- [x] 4.4 Create `versioning.md` documenting the versioned namespace and interface inheritance pattern, then verify examples show how to add v2 interface inheriting from v1
- [x] 4.5 Create `errors.md` documenting the error enum pattern and mapping to protobuf, then verify error codes match crypto.proto values

## 5. Validation and Review

- [x] 5.1 Run `openspec validate` to ensure the meta-spec is valid, then verify no validation errors
- [x] 5.2 Review all documentation for consistency and completeness, then verify all standards from the spec are documented
- [x] 5.3 Test that examples in documentation are syntactically correct C++ (conceptually), then verify no obvious errors in code examples
- [x] 5.4 Ensure all file paths and directory structures are correct, then verify paths match the project's existing structure

## 6. Integration with Project Documentation

- [x] 6.1 Update main project README or documentation to reference the crypto meta-spec, then verify reference is clear and discoverable
- [x] 6.2 Add link to meta-spec from any existing crypto-related documentation, then verify links are correct
- [x] 6.3 Document how to apply these standards when implementing new crypto features, then verify guidance is actionable

## Workflow follow-up

- Archive the change after the meta-spec is reviewed and approved by the team.
- Verify the archived spec is accessible at `openspec/specs/_meta/crypto/spec.md`.
- Communicate the new standards to the development team.
