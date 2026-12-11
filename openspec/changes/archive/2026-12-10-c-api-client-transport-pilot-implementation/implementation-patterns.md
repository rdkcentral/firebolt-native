# C API Implementation Patterns

This document summarizes the patterns and learnings from the pilot implementation of the C API wrappers.

## Handle Management Pattern

### Pattern Description
Each C API object (client, interface, operation, subscription) uses an opaque handle (`void*` or `uint64_t`) that maps to a C++ object via a global `std::unordered_map`.

### Implementation
```cpp
// Global handle map
static std::unordered_map<firebolt_client_handle_t, firebolt::core::FireboltClient*> g_clientMap;
static std::mutex g_clientMutex;
static uint64_t g_nextHandle = 1;

// Create
firebolt_client_handle_t firebolt_client_create(...) {
    std::lock_guard<std::mutex> lock(g_clientMutex);
    auto* client = new firebolt::core::FireboltClient(...);
    firebolt_client_handle_t handle = reinterpret_cast<firebolt_client_handle_t>(g_nextHandle++);
    g_clientMap[handle] = client;
    return handle;
}

// Destroy
void firebolt_client_destroy(firebolt_client_handle_t handle) {
    std::lock_guard<std::mutex> lock(g_clientMutex);
    auto it = g_clientMap.find(handle);
    if (it != g_clientMap.end()) {
        delete it->second;
        g_clientMap.erase(it);
    }
}
```

### Key Observations
- **Repetitive**: Every interface follows the exact same pattern
- **Simple**: Easy to generate automatically
- **Thread-safety**: Requires mutex protection for global maps

## Type Conversion Pattern

### Pattern Description
C++ model structs are converted to C structs field-by-field. Arrays are converted to comma-separated strings.

### Implementation
```cpp
// Struct conversion
bool firebolt_advertising_advertising_id(
    firebolt_advertising_handle_t handle,
    firebolt_advertising_advertising_id_t* out)
{
    auto* advertising = g_interfaceMap[handle];
    auto op = advertising->Advertisingid();
    auto result = op.Get(5000);
    
    if (result.IsSuccess()) {
        const auto& id = result.Value();
        out->ifa = id.ifa.c_str();
        out->ifa_type = static_cast<uint64_t>(id.ifa_type);
        out->lmt = static_cast<uint64_t>(id.lmt);
        return true;
    }
    return false;
}

// Array to string conversion
std::string join_strings(const std::vector<std::string>& vec) {
    std::ostringstream oss;
    for (size_t i = 0; i < vec.size(); ++i) {
        if (i > 0) oss << ",";
        oss << vec[i];
    }
    return oss.str();
}
```

### Key Observations
- **Moderately repetitive**: Field-by-field conversion follows a pattern
- **Enum handling**: C++ enums need to be cast to C enum values (uint64_t)
- **Array handling**: Simple join to comma-separated string works for small arrays
- **Complexity**: Nested objects would require recursive conversion (not tested in pilot)

## Interface Retrieval Pattern

### Pattern Description
Interface handles are retrieved from the C++ FireboltClient using `GetInterface<T>()`.

### Implementation
```cpp
firebolt_advertising_handle_t firebolt_advertising_create(firebolt_client_handle_t client) {
    std::lock_guard<std::mutex> lock(g_advertisingMutex);
    
    auto* cpp_client = g_clientMap[client];
    auto& advertising = cpp_client->GetInterface<firebolt::core::advertising::Advertising>();
    
    firebolt_advertising_handle_t handle = reinterpret_cast<firebolt_advertising_handle_t>(g_nextHandle++);
    g_interfaceMap[handle] = &advertising;
    return handle;
}
```

### Key Observations
- **Repetitive**: Every interface uses identical pattern
- **Simple**: Very easy to generate
- **Type-specific**: Each interface needs its own type parameter to `GetInterface<T>`

## Callback Bridging Pattern

### Pattern Description
C callbacks are stored and invoked via C++ lambda wrappers that handle type conversion.

### Implementation
```cpp
// Transport callback registration
void firebolt_text_transport_on_message_received(
    firebolt_text_transport_handle_t handle,
    firebolt_text_message_callback_t callback,
    void* user_data)
{
    auto* transport = g_textTransportMap[handle];
    
    // Register C++ callback that invokes the C callback
    transport->onMessageReceived([callback, user_data](const std::string& message) {
        if (callback) {
            callback(message.c_str(), user_data);
        }
    });
}
```

### Key Observations
- **Moderately repetitive**: Callback registration pattern is consistent
- **Lifetime**: User data must be stored and passed through
- **Type conversion**: Lambda wrapper handles C++ → C type conversion

## Operation/Subscription Pattern

### Pattern Description
Operations and subscriptions are wrapped with handle management for tracking.

### Implementation
```cpp
// Operation wrapper
struct OperationWrapper {
    std::unique_ptr<firebolt::common::FireboltOperation<uint64_t>> operation;
    std::string result_json;
};

firebolt_operation_handle_t firebolt_client_send(...) {
    auto op = std::make_unique<firebolt::common::FireboltOperation<uint64_t>>(
        client->Send<uint64_t>(method, params)
    );
    
    auto* wrapper = new OperationWrapper();
    wrapper->operation = std::move(op);
    
    firebolt_operation_handle_t op_handle = reinterpret_cast<firebolt_operation_handle_t>(g_nextHandle++);
    g_operationMap[op_handle] = wrapper;
    return op_handle;
}
```

### Key Observations
- **Repetitive**: Operation and subscription wrappers follow same pattern
- **Memory management**: Requires careful handle-to-object mapping
- **Complex**: More complex than simple interface wrappers

## String Lifetime Pattern

### Pattern Description
Input strings are caller-owned. Output strings in structs are library-owned and valid until the next call.

### Key Observations
- **Simple**: No copying for inputs
- **Risk**: Output strings in structs have unclear lifetime (static storage used in pilot)
- **Needs improvement**: Should use explicit lifetime management or require caller to free

## Code Generation Recommendation

### Simple Patterns (Highly Suitable for Generation)
- **Handle management**: Every interface uses identical global map pattern
- **Interface retrieval**: Every interface uses identical `GetInterface<T>` pattern
- **Lifecycle functions**: create/destroy are identical across all interfaces

### Moderate Patterns (Suitable for Generation with Templates)
- **Type conversion**: Field-by-field conversion is pattern-based but type-specific
- **Callback registration**: Pattern is consistent but type signatures vary

### Complex Patterns (May Require Manual Implementation)
- **Event subscription**: Requires type-erased callback storage and event delivery bridging
- **String lifetime**: Requires careful memory management decisions

### Recommendation
**Hybrid approach**: Generate the repetitive patterns (handle management, interface retrieval, lifecycle) and manually implement the complex cases (event subscriptions, complex type conversions). This reduces maintenance burden while preserving control over tricky areas.

## Generator Implementation Learnings

### Generator Overview
A Python code generator (`tools/generate_c_implementations.py`) was implemented to automate the generation of C++ wrapper implementations for 15 pending core interfaces. The generator:
- Reads C headers from `include/firebolt/c/` to extract function signatures and struct definitions
- Reads C++ interface headers from `include/firebolt/core/` to extract method signatures
- Uses Jinja2 templates to generate C++ wrapper implementations
- Generates test stubs following the async callback pattern

### Parsing Strategy
**Decision**: Use regex-based parsing for both C and C++ headers.

**Rationale**:
- C headers and C++ interface headers both follow consistent, structured patterns
- Avoids pycparser dependency complexity in externally-managed Python environments
- Sufficient for the structured headers in this codebase
- Simpler to maintain and debug

**Limitations**:
- May fail if header patterns change significantly
- Cannot handle complex preprocessor directives or macros
- Manual validation needed for unusual header structures

### Type Mapping System
**Decision**: Use a direct type mapping table from C++ types to C types.

**Implemented mappings**:
| C++ Type | C Type |
|----------|--------|
| bool | bool |
| std::string | const char* |
| int64_t | int64_t |
| uint64_t | uint64_t |
| double | double |
| float | float |
| int | int32_t |
| unsigned int | uint32_t |

**Limitations**:
- Struct types require field-by-field conversion
- Enum types need static_cast to C enum representation
- Array types are converted to comma-separated strings (simple but lossy)
- Nested objects are handled as opaque handles (not fully implemented)

### Template-Based Generation
**Decision**: Use Jinja2 templates with context data extracted from headers.

**Templates**:
- `templates/cpp_impl.j2`: Generates C++ wrapper implementation
- `templates/test_stub.j2`: Generates test stub following async callback pattern

**Advantages**:
- Templates are easier to read and modify than AST manipulation
- Patterns are repetitive and well-structured
- Template changes don't require understanding the generator's internal AST
- Easier to add special cases for complex patterns

### MANUAL REVIEW Comments
The generator marks complex sections with `// MANUAL REVIEW` comments to indicate areas requiring manual completion:
- Async operation callbacks (FireboltOperation<T> result handling)
- Event subscription callbacks (event data conversion)
- Complex type conversions (nested structs, custom types)

These sections are generated as stubs that need manual implementation to properly handle the async/callback patterns.

### TODO Detection and Preservation
The generator detects existing non-TODO implementations and skips generating code for those functions, preserving manual work:
- Checks if function body contains `// TODO` comments
- Preserves existing manual implementations
- Allows hybrid approach: generate simple patterns, hand-write complex ones

### Test Stub Generation
The generator can generate test stubs using `--generate-tests` flag:
- Follows the async callback pattern from `test_accessibility.cpp`
- Includes transport creation, client creation, and interface lifecycle tests
- Includes version info test
- Has TODO placeholders for method-specific tests

### Patterns Requiring Manual Patches
Based on generator implementation, the following patterns require manual patches:

1. **FireboltOperation<T> callback attachment**: The generator creates stub async handlers that return "Not implemented - async operation". Proper callback attachment and result conversion requires manual implementation for each interface.

2. **Event subscription data conversion**: The generator creates stub event handlers. Converting C++ event models to C structs requires manual implementation for each event type.

3. **Nested struct conversion**: The generator handles flat struct field conversion. Nested objects require recursive conversion logic that is not implemented.

4. **Enum type mapping**: The generator attempts basic enum casting but may miss enum value mappings between C++ and C representations.

5. **String lifetime management**: The generator uses static storage for output strings (simple but not production-ready). Proper lifetime management requires manual decisions.

### Generator Limitations
- **Missing enum type definitions**: Some C headers reference enum types that are not defined (e.g., `firebolt_device_device_class_t`, `firebolt_lifecycle2_lifecycle_state_t`). These need to be fixed in the C header generator first.

- **C++ header pattern assumptions**: The generator assumes specific patterns from current C++ interface headers. If patterns change, the generator may need updates.

- **Complex type inference**: The generator uses a simple type mapping table. Complex template types or custom types may require additional mappings.

- **Error handling**: Generated code has basic error handling but may need refinement for production use.
