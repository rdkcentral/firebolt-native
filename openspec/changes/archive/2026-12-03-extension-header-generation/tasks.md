# Tasks

## 1. Create Extension Spec Files

- [x] 1.1 Create openspec/specs/api/extension/nrdp/spec.md with NRDP module specification and verify the file exists with correct YAML structure
- [x] 1.2 Create openspec/specs/api/extension/larboard/spec.md with Larboard module specification and verify the file exists with correct YAML structure

## 2. Modify Generator Script

- [x] 2.1 Add --extension command-line flag argument to scripts/generate_headers.py and verify the flag is accepted without error
- [x] 2.2 Add conditional logic to set spec_dir to openspec/specs/api/extension/ when --extension flag is set and verify the path is correctly set
- [x] 2.3 Add conditional logic to set output_dir to include/firebolt/extension/ when --extension flag is set and verify the path is correctly set
- [x] 2.4 Add conditional logic to set test filename pattern to test_extension_<module>.cpp when --extension flag is set and verify the pattern is correctly set
- [x] 2.5 Modify generate_header function to use nested output path include/firebolt/extension/<Module>/<module>.h when --extension flag is set and verify the directory structure is created
- [x] 2.6 Modify namespace generation to use firebolt::extension::<module_lower> when --extension flag is set and verify the namespace is correct in generated headers
- [x] 2.7 Modify header include path in generated headers to use firebolt/extension/<Module>/<module>.h when --extension flag is set and verify the include path is correct
- [x] 2.8 Update main() function help text to document --extension flag and verify the help message displays correctly

## 3. Generate Extension Headers

- [x] 3.1 Run generator with --extension flag for NRDP spec and verify include/firebolt/extension/NRDP/nrdp.h is generated
- [x] 3.2 Run generator with --extension flag for Larboard spec and verify include/firebolt/extension/Larboard/larboard.h is generated
- [x] 3.3 Verify NRDP header uses namespace firebolt::extension::nrdp and contains INRDP interface, NRDP implementation, and NRDPInterface getter
- [x] 3.4 Verify Larboard header uses namespace firebolt::extension::larboard and contains ILarboard interface, Larboard implementation, and LarboardInterface getter
- [x] 3.5 Verify NRDP header includes all actions (esn, interfaces, interfaceConfig, interfaceStatistics, interfaceDetails) with correct signatures
- [x] 3.6 Verify NRDP header includes all events (onInterfaceStatusChanged, onInterfaceConfigChanged, onInterfaceDetailsChanged) with correct signatures
- [x] 3.7 Verify Larboard header includes certScope action with correct signature
- [x] 3.8 Verify NRDP header generates enum types (InterfaceType, InterfaceProtocol) with safe identifiers and toString/fromString helpers
- [x] 3.9 Verify NRDP header generates inline object types for complex result/payload structures with write/read methods

## 4. Generate Extension Tests

- [x] 4.1 Run generator with --extension flag and verify tests/integration/test_extension_nrdp.cpp is generated
- [x] 4.2 Run generator with --extension flag and verify tests/integration/test_extension_larboard.cpp is generated
- [x] 4.3 Verify NRDP test includes instantiation test and compiles successfully
- [x] 4.4 Verify Larboard test includes instantiation test and compiles successfully
- [x] 4.5 Verify NRDP test includes event subscription tests for all three events and compiles successfully

## 5. Verification

- [x] 5.1 Verify core module generation still works by running generator without --extension flag and confirming include/firebolt/core/ headers are unchanged
- [x] 5.2 Verify extension headers can be included with #include <firebolt/extension/NRDP/nrdp.h> and compile in a test program
- [x] 5.3 Verify extension headers can be included with #include <firebolt/extension/Larboard/larboard.h> and compile in a test program
- [x] 5.4 Verify no "netflix" references exist in extension spec files or generated headers
- [x] 5.5 Run existing integration tests to ensure core module generation is not broken

## 6. Add CMake Install Rules

- [x] 6.1 Add CMake option FIREBOLT_INSTALL_NRDP (default OFF) to control NRDP extension header installation
- [x] 6.2 Add CMake option FIREBOLT_INSTALL_LARBOARD (default OFF) to control Larboard extension header installation
- [x] 6.3 Add install() command for NRDP extension header to install include/firebolt/extension/NRDP/nrdp.h when FIREBOLT_INSTALL_NRDP is ON
- [x] 6.4 Add install() command for Larboard extension header to install include/firebolt/extension/Larboard/larboard.h when FIREBOLT_INSTALL_LARBOARD is ON
- [x] 6.5 Verify CMake build with -DFIREBOLT_INSTALL_NRDP=ON installs NRDP header to correct location
- [x] 6.6 Verify CMake build with -DFIREBOLT_INSTALL_LARBOARD=ON installs Larboard header to correct location
- [x] 6.7 Verify CMake build without flags does not install extension headers
