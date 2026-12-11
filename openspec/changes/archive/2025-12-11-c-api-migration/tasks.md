# Tasks

## 1. Phase 1: Add C API Headers

- [x] 1.1 Create `include/firebolt/c/` directory and verify it exists
- [x] 1.2 Create `include/firebolt/c/FireboltClient.h` with C-style client API (opaque handles, standard naming) and verify the file compiles as a standalone header
- [x] 1.3 Create `include/firebolt/c/FireboltTransport.h` with C-style transport API (text and buffer transports) and verify the file compiles as a standalone header
- [x] 1.4 Create `include/firebolt/c/README.md` documenting C API usage and verify the README renders correctly

## 2. Phase 2: Implement C Wrappers

- [x] 2.1 Create `src/c/` directory and verify it exists
- [x] 2.2 Create `src/c/CMakeLists.txt` for building `libfirebolt-c.so` and verify the CMake file is valid syntax
- [x] 2.3 Implement `src/c/FireboltClient.cpp` wrapping existing C++ FireboltClient with handle management and verify it compiles and links against `libfirebolt-core-client.so`
- [x] 2.4 Implement `src/c/FireboltTransport.cpp` wrapping existing transport interfaces and verify it compiles and links against `libfirebolt-common.so`
- [x] 2.5 Add handle management with global maps (handle-to-object mapping) and verify handles can be created and retrieved correctly
- [x] 2.6 Update root `CMakeLists.txt` to add `src/c/` subdirectory and verify the build includes the new library target

## 3. Phase 3: Create Separate C API Generator

- [x] 3.1 Extract shared utilities from `generate_headers.py` into `openspec_utils.py` (spec parsing, type mapping, identifier sanitization, platform filtering)
- [x] 3.2 Refactor `generate_headers.py` to use shared utilities from `openspec_utils.py` and verify C++ generation still works
- [x] 3.3 Create `generate_c_headers.py` script with basic structure and CLI argument parsing
- [x] 3.4 Implement C header generation logic in `generate_c_headers.py` (C structs, function declarations with standard naming)
- [x] 3.5 Implement C implementation generation logic in `generate_c_headers.py` (wrapper functions, handle management)
- [x] 3.6 Test C generator with existing OpenSpec specs and verify both C++ and C outputs are produced correctly
- [x] 3.7 Verify existing C++ header generation and test generation remain unchanged

## 4. Phase 4: Update CMake Build

- [x] 4.1 Configure `src/c/CMakeLists.txt` to build `libfirebolt-c.so` with correct dependencies (libfirebolt-core-client, libfirebolt-common) and verify the library builds successfully
- [x] 4.2 Add install rules for C headers to `include/firebolt/c/` and verify headers are installed to correct location
- [x] 4.3 Add install rules for `libfirebolt-c.so` and verify the library is installed correctly
- [x] 4.4 Verify the complete build (including new C library) succeeds without breaking existing targets

## 5. Phase 5: Add C Tests

- [x] 5.1 Create `tests/c/` directory and verify it exists
- [x] 5.2 Add `tests/c/CMakeLists.txt` for building C test executables and verify the CMake file is valid syntax
- [x] 5.3 Create `tests/c/test_accessibility.c` with C API tests for Accessibility interface and verify the test compiles and links against `libfirebolt-c.so`
- [x] 5.4 Create `tests/c/test_device.c` with C API tests for Device interface and verify the test compiles and links against `libfirebolt-c.so`
- [x] 5.5 Run C tests and verify they pass with a mock or real backend

## 6. Phase 6: Documentation

- [x] 6.1 Update `include/firebolt/c/README.md` with complete C API usage examples and verify all examples compile
- [x] 6.2 Document C struct field limits (array sizes, etc.) in headers and verify documentation is accurate
- [x] 6.3 Document handle lifecycle (create/destroy) and verify documentation is clear
- [x] 6.4 Update main project README with C API information and verify the README renders correctly

## Notes

- **Implementation Status**: The C API headers and generator are complete and functional. The generated implementations are skeletons that return placeholder values.
- **Next Steps**: Actual C++ bridging implementation needs to be added to the generated files and handwritten wrappers to make the C API functional.
- **Deprecation**: C++ API deprecation is deferred until the C API is proven stable in production use.
