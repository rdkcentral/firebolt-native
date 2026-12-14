# Tasks

## 1. Simplified V1-Only Generator Updates

- [x] 1.1 Add baseline field parsing to generate_headers.py with default V1 fallback
- [x] 1.2 Modify generate_model_types to only output declarations (move implementations to .cpp)
- [x] 1.3 Add generate_model_implementations function for .cpp file generation
- [x] 1.4 Modify generate_implementation to generate DeviceImpl class in .cpp instead of inline
- [x] 1.5 Update generate_header to call .cpp generation and output to impl-dir
- [x] 1.6 Add --surface and --extension command-line flags
- [x] 1.7 Add --impl-dir command-line flag for .cpp output directory
- [x] 1.8 Generate CMakeLists.txt per module template
- [x] 1.9 Add SO_VERSION file creation/increment function
- [x] 1.10 Update root CMakeLists.txt with per-surface generation targets

## 2. Update Existing Specs

- [x] 2.1 Add `baseline: V1` to all 13 core module spec files
- [x] 2.2 Add `baseline: V1` to Larboard extension spec
- [x] 2.3 Add `baseline: V1` to NRDP extension spec

## 3. Restructure Build System

- [x] 3.1 Create src/core/SO_VERSION file with value "1"
- [x] 3.2 Create src/core/device/ directory with src/ subdirectory
- [x] 3.3 Create src/core/lifecycle/ directory with src/ subdirectory
- [x] 3.4 Create src/core/ directory structure for remaining 11 core modules
- [x] 3.5 Create src/extension/larboard/ directory with SO_VERSION and src/ subdirectory
- [x] 3.6 Create src/extension/nrdp/ directory with SO_VERSION and src/ subdirectory
- [x] 3.7 Create src/core/CMakeLists.txt
- [x] 3.8 Create src/extension/CMakeLists.txt
- [x] 3.9 Update root CMakeLists.txt to add src/core and src/extension subdirectories

## 4. Test and Verify

- [x] 4.1 Run generator for one core module and verify header + .cpp are generated
- [x] 4.2 Verify CMakeLists.txt is generated correctly
- [x] 4.3 Verify build succeeds for the test module
- [x] 4.4 Run generator for one extension module and verify
- [x] 4.5 Run generator for all 13 core modules (device, lifecycle, and remaining 11 modules)
- [x] 4.6 Verify headers and .cpp files are generated correctly for all core modules
- [x] 4.7 Verify CMakeLists.txt files are generated correctly for all core modules
- [x] 4.8 Verify build succeeds for all core modules (with flattened directory structure)
- [x] 4.9 Run generator for both extension modules (larboard, nrdp)
- [x] 4.10 Verify headers and .cpp files are generated correctly for both extension modules
- [x] 4.11 Verify build succeeds for both extension modules
