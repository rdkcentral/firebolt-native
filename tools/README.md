# C API Implementation Generator

This directory contains tools for generating C API wrapper implementations from existing C headers and C++ interfaces.

## generate_c_implementations.py

Generates C++ wrapper implementations (C++ code in `src/c/` that bridges to existing C++ interfaces) by applying validated patterns from the C API pilot across all pending core interfaces.

### Prerequisites

- Python 3.7 or higher
- Jinja2: `pip install jinja2`
- Optional: pycparser (not currently used, regex-based parsing is used instead)

### Usage

```bash
# Generate all interface implementations
python3 tools/generate_c_implementations.py

# Generate test stubs for all interfaces
python3 tools/generate_c_implementations.py --generate-tests

# Generate specific interfaces
python3 tools/generate_c_implementations.py --interfaces device audio

# Generate test stubs for specific interfaces
python3 tools/generate_c_implementations.py --generate-tests --interfaces device audio

# Preview changes without writing files (dry-run)
python3 tools/generate_c_implementations.py --dry-run

# Specify custom directories
python3 tools/generate_c_implementations.py \
    --c-headers-dir include/firebolt/c \
    --cpp-headers-dir include/firebolt/core \
    --output-dir src/c \
    --test-output-dir tests/c
```

### Command-Line Options

| Option | Default | Description |
|--------|---------|-------------|
| `--c-headers-dir` | `include/firebolt/c` | Directory containing C header files |
| `--cpp-headers-dir` | `include/firebolt/core` | Directory containing C++ interface headers |
| `--output-dir` | `src/c` | Directory to write generated C++ implementations |
| `--test-output-dir` | `tests/c` | Directory to write generated test stubs |
| `--dry-run` | false | Preview changes without writing files |
| `--interfaces` | all pending | Specific interfaces to generate (e.g., device audio) |
| `--generate-tests` | false | Generate test stubs instead of implementations |
| `--skip-deps-check` | false | Skip dependency check (for development) |

### How It Works

1. **Parses C headers** from `include/firebolt/c/*.h` to extract:
   - Function signatures (async methods with callbacks, event subscriptions)
   - Struct definitions and fields
   - Handle types
   - Callback type definitions

2. **Parses C++ headers** from `include/firebolt/core/*.h` to extract:
   - Interface class names
   - Method signatures (including `FireboltOperation<T>` return types)
   - Subscription methods
   - Namespace paths

3. **Generates implementations** using Jinja2 templates:
   - Handle management (global maps, mutex, handle IDs)
   - Lifecycle functions (create, destroy, get_version_info)
   - Async callback wrappers (with MANUAL REVIEW comments for proper async handling)
   - Event subscription wrappers (with MANUAL REVIEW comments)
   - Type conversion code

### Templates

- `templates/cpp_impl.j2`: Template for C++ implementation files
- `templates/test_stub.j2`: Template for test stub files (async callback pattern)

### MANUAL REVIEW Comments

The generator marks sections that require manual completion with `// MANUAL REVIEW` comments:

- **Async operation handling**: C++ `FireboltOperation<T>` methods need proper callback attachment and result conversion
- **Event subscription handling**: C++ `FireboltSubscription` methods need proper lambda wrapping and event data conversion

These sections are generated as stubs that compile but return "Not implemented - async operation" errors. The actual async handling requires manual implementation to properly await operations and convert results.

### Known Limitations

- **Missing enum types**: Some C headers reference enum types that are not defined (e.g., `firebolt_device_device_class_t`, `firebolt_lifecycle2_lifecycle_state_t`). These interfaces are commented out in `src/c/CMakeLists.txt` until the header generator is fixed.
- **Async handling**: The generated code has stub async handling. Proper `FireboltOperation<T>` callback attachment and result conversion requires manual implementation.
- **Complex type conversion**: Nested struct conversion and complex type handling may require manual patches.

### Patterns Requiring Manual Patches

The following patterns from the pilot implementation and generator require manual review and patches:

1. **FireboltOperation<T> callback attachment**: The generator creates stub async handlers that return "Not implemented - async operation". Proper callback attachment and result conversion requires manual implementation for each interface. Each async method needs to:
   - Attach a callback to the FireboltOperation<T>
   - Convert the C++ result to the C struct
   - Invoke the C callback with the result storage and error information

2. **Event subscription data conversion**: The generator creates stub event handlers. Converting C++ event models to C structs requires manual implementation for each event type. Each event subscription needs to:
   - Register a C++ event callback with a lambda wrapper
   - Store the C callback and user data
   - Convert C++ event data to C struct format when events arrive
   - Invoke the C callback with event storage, cancelled flag, and user data

3. **Nested struct conversion**: The generator handles flat struct field conversion. Nested objects require recursive conversion logic that is not implemented. Manual patches needed for:
   - Structs containing other structs as fields
   - Structs containing arrays of structs
   - Complex nested model types

4. **Enum type mapping**: The generator attempts basic enum casting but may miss enum value mappings between C++ and C representations. Manual patches needed for:
   - Enum values that don't map 1:1 between C++ and C
   - Custom enum serialization/deserialization

5. **String lifetime management**: The generator uses static storage for output strings (simple but not production-ready). Manual patches needed for:
   - Explicit lifetime management (caller-owned strings with explicit free)
   - Thread-safe string storage
   - Copying strings when needed for persistence

6. **Complex type inference**: The generator uses a simple type mapping table. Manual patches needed for:
   - Complex template types not in the mapping table
   - Custom types that require special conversion logic

### Example: Adding a New Interface

To add a new interface to the generator:

1. Add the C header to `include/firebolt/c/` (e.g., `firebolt_newinterface.h`)
2. Add the C++ header to `include/firebolt/core/` (e.g., `NewInterface.h`)
3. Run the generator:
   ```bash
   python3 tools/generate_c_implementations.py --interfaces newinterface
   ```
4. Review the generated `src/c/firebolt_newinterface.cpp`
5. Add the file to `src/c/CMakeLists.txt`
6. Implement MANUAL REVIEW sections
7. Build and test

### Related Tools

- `scripts/generate_c_headers.py`: Generates C headers from OpenSpec specs (separate from this tool)
