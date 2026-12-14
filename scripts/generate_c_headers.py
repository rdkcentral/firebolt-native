#!/usr/bin/env python3
"""
Firebolt C API Header Generator

Generates C API headers and implementations from OpenSpec YAML specifications.
"""

import argparse
from pathlib import Path
from typing import Dict, List, Any

# Import shared utilities
from openspec_utils import (
    sanitize_identifier,
    strip_event_prefix,
    parse_spec_file,
    filter_by_platform,
    filter_api_by_platform,
    map_type,
    map_result_type,
    get_nested_object_name,
    get_result_model_name,
    get_payload_model_name,
    format_constraint,
    is_enum_type,
    is_enum_numeric,
    TYPE_MAP,
)


# C type mapping from spec types
C_TYPE_MAP = {
    "bool": "bool",
    "boolean": "bool",
    "string": "const char*",
    "integer": "int64_t",
    "unsigned": "uint64_t",
    "double": "double",
    "number": "double",
}


def map_c_type(type_def: Dict[str, Any], required: bool = True, module_types: List[Dict[str, Any]] = None) -> str:
    """Map spec type definition to C type."""
    if type_def is None:
        return "void"
    
    if module_types is None:
        module_types = []
    
    # Handle references first
    ref = None
    if "$ref" in type_def:
        ref = type_def["$ref"]
    elif "type" in type_def and isinstance(type_def["type"], dict) and "$ref" in type_def["type"]:
        ref = type_def["type"]["$ref"]
    
    if ref:
        # Check if it's an enum type
        ref_type_name = ref.replace("#/types/", "") if ref.startswith("#/types/") else ref
        for type_info in module_types:
            if type_info.get("name") == ref_type_name and type_info.get("kind") == "enum":
                # Use string for enum types (ABI stable)
                return "const char*"
        # For C API, use opaque handle for non-enum references
        return "uint64_t"
    
    # Handle primitive types
    if "type" in type_def:
        primitive = type_def["type"]
        if isinstance(primitive, str) and primitive in C_TYPE_MAP:
            return C_TYPE_MAP[primitive]
        elif primitive == "array":
            # Arrays use opaque handles in C API
            return "uint64_t"
        elif primitive == "object":
            # Objects use opaque handles in C API
            return "uint64_t"
    
    return "const char*"  # Default fallback


def to_c_identifier(name: str) -> str:
    """Convert name to C identifier (lowercase with underscores)."""
    # Convert camelCase to snake_case
    result = []
    for i, c in enumerate(name):
        if c.isupper() and i > 0:
            result.append('_')
        result.append(c.lower())
    identifier = ''.join(result)
    
    # Handle C/C++ reserved keywords
    reserved_keywords = {
        'default', 'class', 'struct', 'union', 'enum', 'typedef', 'auto', 'register',
        'static', 'extern', 'const', 'volatile', 'signed', 'unsigned', 'short', 'long',
        'int', 'float', 'double', 'char', 'void', 'bool', 'true', 'false', 'null',
        'if', 'else', 'for', 'while', 'do', 'switch', 'case', 'break', 'continue',
        'return', 'goto', 'sizeof', 'new', 'delete', 'this', 'super', 'private',
        'protected', 'public', 'virtual', 'override', 'final', 'const', 'constexpr',
        'mutable', 'static_cast', 'dynamic_cast', 'reinterpret_cast', 'const_cast',
        'typeid', 'typename', 'template', 'namespace', 'using', 'asm', 'try', 'catch',
        'throw', 'noexcept', 'alignas', 'alignof', 'decltype', 'nullptr', 'and', 'or',
        'not', 'xor', 'bitand', 'bitor', 'compl', 'and_eq', 'or_eq', 'xor_eq', 'not_eq'
    }
    
    if identifier in reserved_keywords:
        identifier = '_' + identifier
    
    return identifier


def generate_c_structs(module: Dict[str, Any], module_lower: str) -> str:
    """Generate C struct definitions for all models."""
    module_types = module.get("types", [])
    code_lines = []
    
    for type_def in module_types:
        name = type_def["name"]
        kind = type_def.get("kind", "object")
        
        # Skip enum types - they use string-based values instead of C structs
        if kind == "enum":
            # Generate validation helper for enum
            enum_name_c = to_c_identifier(name)
            code_lines.append(f"// Enum: {name} (string-based for ABI stability)")
            code_lines.append(f"// Valid values:")
            for value_info in type_def.get("values", []):
                value_id = value_info.get("id", "")
                code_lines.append(f"//   - \"{value_id}\"")
            # Validation helper
            code_lines.append(f"bool firebolt_{module_lower}_{enum_name_c}_is_valid(const char* value);")
            code_lines.append("")
            continue
        
        if kind != "object":
            continue  # Only generate structs for objects
        
        # Generate C struct for all objects (not just simple ones)
        struct_name = f"firebolt_{module_lower}_{to_c_identifier(name)}_t"
        code_lines.append(f"// Model: {name}")
        code_lines.append(f"typedef struct {{")
        
        for prop in type_def.get("properties", []):
            prop_name = prop["name"]
            prop_type_def = prop
            prop_type = prop.get("type", "string")
            
            # Check if property is an enum reference
            prop_ref = prop_type_def.get("$ref") if isinstance(prop_type_def, dict) else None
            if prop_ref:
                # Check if it's an enum type
                ref_type_name = prop_ref.replace("#/types/", "") if prop_ref.startswith("#/types/") else prop_ref
                is_enum = False
                for type_info in module_types:
                    if type_info.get("name") == ref_type_name and type_info.get("kind") == "enum":
                        is_enum = True
                        break
                if is_enum:
                    # Use string for enum types (ABI stable)
                    code_lines.append(f"    const char* {to_c_identifier(prop_name)};  // Enum value as string")
                    continue
            
            # Map to C type
            if prop_type == "array":
                # Fixed-size array for C struct
                items_def = prop.get("items", {"type": "string"})
                item_c_type = map_c_type(items_def, True)
                # Use string representation for arrays instead of fixed-size arrays
                # This avoids the fixed-size limitation and allows dynamic sizing
                code_lines.append(f"    const char* {to_c_identifier(prop_name)};  // Array as string (comma-separated or JSON)")
            elif prop_type == "object" and "properties" in prop:
                # Nested object - use opaque handle
                code_lines.append(f"    uint64_t {to_c_identifier(prop_name)};  // Opaque handle for nested object")
            else:
                c_type = map_c_type(prop, prop.get("required", True))
                constraint = format_constraint(prop)
                constraint_comment = f"  // Constraints: {constraint}" if constraint else ""
                code_lines.append(f"    {c_type} {to_c_identifier(prop_name)};{constraint_comment}")
        
        code_lines.append(f"}} {struct_name};")
        code_lines.append("")
    
    return "\n".join(code_lines)


def get_struct_name_from_ref(ref: str, module_lower: str) -> str:
    """Extract struct name from a $ref like '#/types/SomeType'."""
    if ref.startswith("#/types/"):
        type_name = ref.replace("#/types/", "")
        return f"firebolt_{module_lower}_{to_c_identifier(type_name)}_t"
    elif ref.startswith("shared:"):
        type_name = ref.replace("shared:", "")
        return f"firebolt_shared_{to_c_identifier(type_name)}_t"
    else:
        return f"firebolt_{module_lower}_{to_c_identifier(ref)}_t"


def generate_interface_declarations(module: Dict[str, Any], module_lower: str) -> str:
    """Generate C function declarations for interface methods."""
    actions = module.get("actions", [])
    properties = module.get("properties", [])
    events = module.get("events", [])
    module_types = module.get("types", [])
    code_lines = []
    
    # Handle typedef for interface handle
    module_name = module["module"]
    module_version = module.get("version", "1.0")
    interface_handle = f"firebolt_{module_lower}_handle_t"
    code_lines.append(f"// Interface version: {module_version}")
    code_lines.append(f"#define FIREBOLT_{module_lower.upper()}_VERSION {module_version}")
    code_lines.append(f"")
    code_lines.append(f"typedef void* {interface_handle};")
    code_lines.append("")
    
    # Lifecycle functions
    code_lines.append(f"{interface_handle} firebolt_{module_lower}_create(firebolt_client_handle_t client);")
    code_lines.append(f"void firebolt_{module_lower}_destroy({interface_handle} handle);")
    code_lines.append("")
    
    # Version info function - uses common struct from firebolt_version.h
    code_lines.append(f"firebolt_version_info_t* firebolt_{module_lower}_get_version_info();")
    code_lines.append("")
    
    # Method declarations with async callback pattern
    for action in actions:
        if not filter_api_by_platform(action, module.get("platform", "both")):
            continue
        
        action_name = action["name"]
        method_name_c = to_c_identifier(action_name)
        result_def = action.get("result")
        params = action.get("params", [])
        
        if result_def is None:
            result_def = {"type": "void"}
        
        # Determine if we should use struct-based parameters (1+ params for ABI stability)
        use_param_struct = len(params) >= 1
        
        if use_param_struct:
            # Generate parameter struct
            param_struct_name = f"firebolt_{module_lower}_{method_name_c}_params_t"
            code_lines.append(f"// Parameters for {action_name}")
            code_lines.append(f"typedef struct {{")
            for param in params:
                param_name = to_c_identifier(param["name"])
                param_type_def = param
                param_type = param.get("type", "string")
                
                # Check if param is an enum reference
                param_ref = param_type_def.get("$ref") if isinstance(param_type_def, dict) else None
                # Handle nested $ref (type: { $ref: ... })
                if not param_ref and "type" in param_type_def and isinstance(param_type_def["type"], dict):
                    param_ref = param_type_def["type"].get("$ref")
                
                if param_ref:
                    # For ABI stability, treat all shared refs as strings
                    if param_ref.startswith("shared:"):
                        code_lines.append(f"    const char* {param_name};")
                    else:
                        # Check if it's an enum type
                        ref_type_name = param_ref.replace("#/types/", "") if param_ref.startswith("#/types/") else param_ref
                        is_enum = False
                        for type_info in module_types:
                            if type_info.get("name") == ref_type_name and type_info.get("kind") == "enum":
                                is_enum = True
                                break
                        if is_enum:
                            code_lines.append(f"    const char* {param_name};")
                        else:
                            code_lines.append(f"    uint64_t {param_name};")
                else:
                    c_type = map_c_type(param, param.get("required", True), module_types)
                    code_lines.append(f"    {c_type} {param_name};")
            code_lines.append(f"}} {param_struct_name};")
            code_lines.append(f"")
        
        # Build parameter list
        param_list = [f"{interface_handle} handle"]
        
        if use_param_struct:
            param_struct_name = f"firebolt_{module_lower}_{method_name_c}_params_t"
            param_list.append(f"const {param_struct_name}* params")
        else:
            for param in params:
                param_name = to_c_identifier(param["name"])
                param_type_def = param
                param_type = param.get("type", "string")
                
                # Check if param is an enum reference
                param_ref = param_type_def.get("$ref") if isinstance(param_type_def, dict) else None
                # Handle nested $ref (type: { $ref: ... })
                if not param_ref and "type" in param_type_def and isinstance(param_type_def["type"], dict):
                    param_ref = param_type_def["type"].get("$ref")
                
                if param_ref:
                    # For ABI stability, treat all shared refs as strings
                    # Shared types like AgePolicy are enums that should use string values
                    if param_ref.startswith("shared:"):
                        param_list.append(f"const char* {param_name}")
                    else:
                        # Check if it's an enum type
                        ref_type_name = param_ref.replace("#/types/", "") if param_ref.startswith("#/types/") else param_ref
                        is_enum = False
                        for type_info in module_types:
                            if type_info.get("name") == ref_type_name and type_info.get("kind") == "enum":
                                is_enum = True
                                break
                        if is_enum:
                            # Use string for enum types (ABI stable)
                            param_list.append(f"const char* {param_name}")
                        else:
                            # Use opaque handle for complex types
                            param_list.append(f"uint64_t {param_name}")
                else:
                    c_type = map_c_type(param, param.get("required", True), module_types)
                    param_list.append(f"{c_type} {param_name}")
        
        # Determine result_storage type based on result_def
        result_type_str = "void*"
        ref = result_def.get("$ref") if isinstance(result_def, dict) else None
        if ref:
            ref_type_name = ref.replace("#/types/", "") if ref.startswith("#/types/") else ref
            is_enum = False
            for type_info in module_types:
                if type_info.get("name") == ref_type_name and type_info.get("kind") == "enum":
                    is_enum = True
                    break
            if is_enum:
                result_type_str = "const char**"
            else:
                struct_name = get_struct_name_from_ref(ref, module_lower)
                result_type_str = f"{struct_name}*"
        else:
            result_type = result_def.get("type", "void")
            if result_type == "object" and "properties" in result_def:
                struct_name = f"firebolt_{module_lower}_{to_c_identifier(action_name)}_t"
                result_type_str = f"{struct_name}*"
            elif result_type != "void":
                c_type = map_c_type(result_def, True, module_types)
                result_type_str = f"{c_type}*"
        
        # Add result_storage and callback parameters
        param_list.append(f"{result_type_str} result_storage")
        param_list.append("firebolt_callback_t callback")
        param_list.append("void* user_data")
        param_list.append("uint32_t timeout_ms")
        
        # Generate function declaration
        code_lines.append(f"void firebolt_{module_lower}_{method_name_c}({', '.join(param_list)});")
        
        code_lines.append("")
    
    # Property declarations (async callbacks with caller-provided storage)
    for prop in properties:
        if not filter_api_by_platform(prop, module.get("platform", "both")):
            continue
        
        prop_name = prop["name"]
        method_name_c = f"get_{to_c_identifier(prop_name)}"
        result_def = prop.get("result")
        
        if result_def is None:
            result_def = {"type": "string"}
        
        # Check for $ref first
        ref = result_def.get("$ref") if isinstance(result_def, dict) else None
        if ref:
            # Check if it's an enum type - use string for enums
            ref_type_name = ref.replace("#/types/", "") if ref.startswith("#/types/") else ref
            is_enum = False
            for type_info in module_types:
                if type_info.get("name") == ref_type_name and type_info.get("kind") == "enum":
                    is_enum = True
                    break
            if is_enum:
                # Use string for enum types (ABI stable)
                code_lines.append(f"void firebolt_{module_lower}_{method_name_c}({interface_handle} handle, const char** result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);")
            else:
                struct_name = get_struct_name_from_ref(ref, module_lower)
                code_lines.append(f"void firebolt_{module_lower}_{method_name_c}({interface_handle} handle, {struct_name}* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);")
        else:
            result_type = result_def.get("type", "void")
            # For object results with inline properties, use struct pointer out-parameter
            if result_type == "object" and "properties" in result_def:
                # Use the property name for the struct
                struct_name = f"firebolt_{module_lower}_{to_c_identifier(prop_name)}_t"
                code_lines.append(f"void firebolt_{module_lower}_{method_name_c}({interface_handle} handle, {struct_name}* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);")
            elif result_type == "void":
                code_lines.append(f"void firebolt_{module_lower}_{method_name_c}({interface_handle} handle, void* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);")
            else:
                # Primitive return type - use out-parameter pattern for consistency
                c_type = map_c_type(result_def, True, module_types)
                code_lines.append(f"void firebolt_{module_lower}_{method_name_c}({interface_handle} handle, {c_type}* result_storage, firebolt_callback_t callback, void* user_data, uint32_t timeout_ms);")
        
        code_lines.append("")
    
    # Event subscription functions (caller provides storage)
    for event in events:
        if not filter_api_by_platform(event, module.get("platform", "both")):
            continue
        
        event_name = event["name"]
        event_method_c = to_c_identifier(event_name)
        payload_def = event.get("payload")
        
        if payload_def is None:
            payload_def = {"type": "object"}
        
        # Determine event storage type
        ref = payload_def.get("$ref") if isinstance(payload_def, dict) else None
        if ref:
            # Check if it's an enum type - use string for enums
            ref_type_name = ref.replace("#/types/", "") if ref.startswith("#/types/") else ref
            is_enum = False
            for type_info in module_types:
                if type_info.get("name") == ref_type_name and type_info.get("kind") == "enum":
                    is_enum = True
                    break
            if is_enum:
                # Use string for enum types (ABI stable)
                code_lines.append(f"firebolt_subscription_handle_t firebolt_{module_lower}_{event_method_c}({interface_handle} handle, const char** event_storage, firebolt_event_callback_t callback, void* user_data);")
            else:
                struct_name = get_struct_name_from_ref(ref, module_lower)
                code_lines.append(f"firebolt_subscription_handle_t firebolt_{module_lower}_{event_method_c}({interface_handle} handle, {struct_name}* event_storage, firebolt_event_callback_t callback, void* user_data);")
        else:
            payload_type = payload_def.get("type", "void")
            if payload_type == "object" and "properties" in payload_def:
                # Generate a struct for the event payload
                event_struct_name = f"firebolt_{module_lower}_{to_c_identifier(strip_event_prefix(event_name))}_t"
                code_lines.append(f"// Event: {event_name}")
                code_lines.append(f"typedef struct {{")
                for prop in payload_def.get("properties", []):
                    prop_name = prop["name"]
                    prop_type_def = prop
                    prop_type = prop.get("type", "string")
                    
                    # Check if property is an enum reference
                    prop_ref = prop_type_def.get("$ref") if isinstance(prop_type_def, dict) else None
                    if prop_ref:
                        # Check if it's an enum type
                        ref_type_name = prop_ref.replace("#/types/", "") if prop_ref.startswith("#/types/") else prop_ref
                        is_enum = False
                        for type_info in module_types:
                            if type_info.get("name") == ref_type_name and type_info.get("kind") == "enum":
                                is_enum = True
                                break
                        if is_enum:
                            # Use string for enum types (ABI stable)
                            code_lines.append(f"    const char* {to_c_identifier(prop_name)};  // Enum value as string")
                            continue
                    
                    # Map to C type
                    c_type = map_c_type(prop, prop.get("required", True), module_types)
                    code_lines.append(f"    {c_type} {to_c_identifier(prop_name)};")
                code_lines.append(f"}} {event_struct_name};")
                code_lines.append(f"")
                code_lines.append(f"firebolt_subscription_handle_t firebolt_{module_lower}_{event_method_c}({interface_handle} handle, {event_struct_name}* event_storage, firebolt_event_callback_t callback, void* user_data);")
            else:
                c_type = map_c_type(payload_def, True, module_types)
                code_lines.append(f"firebolt_subscription_handle_t firebolt_{module_lower}_{event_method_c}({interface_handle} handle, {c_type}* event_storage, firebolt_event_callback_t callback, void* user_data);")
        
        code_lines.append("")
    
    return "\n".join(code_lines)


def generate_c_header(module: Dict[str, Any], output_dir: Path) -> None:
    """Generate C API header for a module."""
    module_name = module["module"]
    module_lower = module_name.lower()
    
    # Use lowercase filename for C API
    header_filename = f"firebolt_{module_lower}.h"
    
    # Generate sections
    structs_code = generate_c_structs(module, module_lower)
    interface_code = generate_interface_declarations(module, module_lower)
    
    # Generate header content
    header_content = f"""/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2026 RDK Management.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef FIREBOLT_C_{module_name.upper()}_H
#define FIREBOLT_C_{module_name.upper()}_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {{
#endif

// ============================================================================
// Type Definitions
// ============================================================================

// Forward declaration for client handle
typedef void* firebolt_client_handle_t;

// Include common headers
#include "firebolt/c/firebolt_version.h"
#include "firebolt/c/firebolt_subscription.h"

// ============================================================================
// Error Handling
// ============================================================================

// Error information structure
// Passed to callbacks when operations fail
typedef struct {{
    int code;              // Error code (0 = success, negative = error)
    char message[256];     // Human-readable error message
}} firebolt_error_t;

// ============================================================================
// Callback Types
// ============================================================================

// Generic callback for async operations
// result_storage: Pointer to caller-provided storage, filled in on success
// error: Error information (null on success)
// user_data: User-provided context
typedef void (*firebolt_callback_t)(void* result_storage, const firebolt_error_t* error, void* user_data);

// Event callback
// event_storage: Pointer to caller-provided storage, filled in with event data
// cancelled: True if event was cancelled
// user_data: User-provided context
typedef void (*firebolt_event_callback_t)(void* event_storage, bool cancelled, void* user_data);

// ============================================================================
// Model Structs
// ============================================================================

// Note: C structs have fixed-size fields. Adding fields requires creating a new struct version
// to maintain ABI stability. For models with arrays or complex structures, opaque handles
// are used instead of C structs.

// ============================================================================
// Handle Lifecycle
// ============================================================================

// IMPORTANT: All handles must be explicitly destroyed to avoid memory leaks.
// - Create: Use *_create() functions
// - Use: Pass handle to API functions
// - Destroy: Call *_destroy() functions when done
// Example:
//   handle_t handle = module_create(client);
//   // ... use handle ...
//   module_destroy(handle);

{structs_code}
{interface_code}
#ifdef __cplusplus
}}
#endif

#endif // FIREBOLT_C_{module_name.upper()}_H
"""
    
    # Write header file
    output_path = output_dir / header_filename
    output_path.parent.mkdir(parents=True, exist_ok=True)
    with open(output_path, 'w') as f:
        f.write(header_content)
    
    print(f"Generated C header: {output_path}")


def generate_handle_management(module_lower: str) -> str:
    """Generate handle management code."""
    interface_handle = f"firebolt_{module_lower}_handle_t"
    return f"""// ============================================================================
// Handle Management
// ============================================================================

namespace {{
    // Global handle maps for {module_lower}
    static std::unordered_map<uint64_t, void*> g_handleMap;
    static std::unordered_map<{interface_handle}, void*> g_interfaceMap;
    static uint64_t g_nextHandle = 1;
}}

"""


def generate_lifecycle_impl(module: Dict[str, Any], module_lower: str) -> str:
    """Generate lifecycle function implementations."""
    module_name = module["module"]
    interface_handle = f"firebolt_{module_lower}_handle_t"
    
    return f"""// ============================================================================
// Lifecycle
// ============================================================================

{interface_handle} firebolt_{module_lower}_create(firebolt_client_handle_t client)
{{
    // TODO: Create interface wrapper and return handle
    return nullptr;
}}

void firebolt_{module_lower}_destroy({interface_handle} handle)
{{
    // TODO: Clean up interface wrapper
}}

"""


def generate_method_implementations(module: Dict[str, Any], module_lower: str, module_types: List[Dict[str, Any]]) -> str:
    """Generate C wrapper function implementations for methods."""
    actions = module.get("actions", [])
    properties = module.get("properties", [])
    code_lines = []
    
    for action in actions:
        if not filter_api_by_platform(action, module.get("platform", "both")):
            continue
        
        action_name = action["name"]
        method_name_c = to_c_identifier(action_name)
        result_def = action.get("result")
        
        if result_def is None:
            result_def = {"type": "void"}
        
        # Check for $ref first
        ref = result_def.get("$ref") if isinstance(result_def, dict) else None
        if ref:
            struct_name = get_struct_name_from_ref(ref, module_lower)
            code_lines.append(f"// Method: {action_name}")
            code_lines.append(f"bool firebolt_{module_lower}_{method_name_c}(firebolt_{module_lower}_handle_t handle, {struct_name}* out, firebolt_error_t* error)")
            code_lines.append(f"{{")
            code_lines.append(f"    if (error) {{ memset(error, 0, sizeof(firebolt_error_t)); }}")
            code_lines.append(f"    // TODO: Call C++ implementation and fill out struct")
            code_lines.append(f"    return false;  // Placeholder")
            code_lines.append(f"}}")
        else:
            result_type = result_def.get("type", "void")
            if result_type == "object" and "properties" in result_def:
                struct_name = f"firebolt_{module_lower}_{to_c_identifier(action_name)}_t"
                code_lines.append(f"// Method: {action_name}")
                code_lines.append(f"bool firebolt_{module_lower}_{method_name_c}(firebolt_{module_lower}_handle_t handle, {struct_name}* out, firebolt_error_t* error)")
                code_lines.append(f"{{")
                code_lines.append(f"    if (error) {{ memset(error, 0, sizeof(firebolt_error_t)); }}")
                code_lines.append(f"    // TODO: Call C++ implementation and fill out struct")
                code_lines.append(f"    return false;  // Placeholder")
                code_lines.append(f"}}")
            elif result_type == "void":
                code_lines.append(f"// Method: {action_name}")
                code_lines.append(f"void firebolt_{module_lower}_{method_name_c}(firebolt_{module_lower}_handle_t handle, firebolt_error_t* error)")
                code_lines.append(f"{{")
                code_lines.append(f"    if (error) {{ memset(error, 0, sizeof(firebolt_error_t)); }}")
                code_lines.append(f"    // TODO: Call C++ implementation")
                code_lines.append(f"}}")
            else:
                c_type = map_c_type(result_def, True)
                code_lines.append(f"// Method: {action_name}")
                code_lines.append(f"bool firebolt_{module_lower}_{method_name_c}(firebolt_{module_lower}_handle_t handle, {c_type}* out, firebolt_error_t* error)")
                code_lines.append(f"{{")
                code_lines.append(f"    if (error) {{ memset(error, 0, sizeof(firebolt_error_t)); }}")
                code_lines.append(f"    // TODO: Call C++ implementation and set out value")
                code_lines.append(f"    return false;  // Placeholder")
                code_lines.append(f"}}")
        
        code_lines.append("")
    
    for prop in properties:
        if not filter_api_by_platform(prop, module.get("platform", "both")):
            continue
        
        prop_name = prop["name"]
        method_name_c = f"get_{to_c_identifier(prop_name)}"
        result_def = prop.get("result")
        
        if result_def is None:
            result_def = {"type": "string"}
        
        # Check for $ref first
        ref = result_def.get("$ref") if isinstance(result_def, dict) else None
        if ref:
            struct_name = get_struct_name_from_ref(ref, module_lower)
            code_lines.append(f"// Property: {prop_name}")
            code_lines.append(f"bool firebolt_{module_lower}_{method_name_c}(firebolt_{module_lower}_handle_t handle, {struct_name}* out, firebolt_error_t* error)")
            code_lines.append(f"{{")
            code_lines.append(f"    if (error) {{ memset(error, 0, sizeof(firebolt_error_t)); }}")
            code_lines.append(f"    // TODO: Call C++ implementation and fill out struct")
            code_lines.append(f"    return false;  // Placeholder")
            code_lines.append(f"}}")
        else:
            result_type = result_def.get("type", "void")
            if result_type == "object" and "properties" in result_def:
                struct_name = f"firebolt_{module_lower}_{to_c_identifier(prop_name)}_t"
                code_lines.append(f"// Property: {prop_name}")
                code_lines.append(f"bool firebolt_{module_lower}_{method_name_c}(firebolt_{module_lower}_handle_t handle, {struct_name}* out, firebolt_error_t* error)")
                code_lines.append(f"{{")
                code_lines.append(f"    if (error) {{ memset(error, 0, sizeof(firebolt_error_t)); }}")
                code_lines.append(f"    // TODO: Call C++ implementation and fill out struct")
                code_lines.append(f"    return false;  // Placeholder")
                code_lines.append(f"}}")
            else:
                c_type = map_c_type(result_def, True)
                code_lines.append(f"// Property: {prop_name}")
                code_lines.append(f"bool firebolt_{module_lower}_{method_name_c}(firebolt_{module_lower}_handle_t handle, {c_type}* out, firebolt_error_t* error)")
                code_lines.append(f"{{")
                code_lines.append(f"    if (error) {{ memset(error, 0, sizeof(firebolt_error_t)); }}")
                code_lines.append(f"    // TODO: Call C++ implementation and set out value")
                code_lines.append(f"    return false;  // Placeholder")
                code_lines.append(f"}}")
        
        code_lines.append("")
    
    return "\n".join(code_lines)


def generate_c_impl(module: Dict[str, Any], impl_dir: Path) -> None:
    """Generate C implementation wrapper for a module."""
    module_name = module["module"]
    module_lower = module_name.lower()
    module_types = module.get("types", [])
    
    # Use lowercase filenames for C API
    header_filename = f"firebolt_{module_lower}.h"
    impl_filename = f"firebolt_{module_lower}.cpp"
    
    # Generate implementation sections
    handle_management_code = generate_handle_management(module_lower)
    lifecycle_code = generate_lifecycle_impl(module, module_lower)
    method_code = generate_method_implementations(module, module_lower, module_types)
    
    # Generate implementation content
    impl_content = f"""/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2026 RDK Management.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "firebolt/c/{header_filename}"
#include "firebolt/core/{module_name}.h"
#include "firebolt/core/FireboltClient.h"
#include <unordered_map>
#include <memory>

{handle_management_code}

// ============================================================================
// C API Implementations
// ============================================================================

extern "C" {{

{lifecycle_code}
{method_code}
}} // extern "C"
"""
    
    # Write implementation file
    impl_path = impl_dir / impl_filename
    impl_path.parent.mkdir(parents=True, exist_ok=True)
    with open(impl_path, 'w') as f:
        f.write(impl_content)
    
    print(f"Generated C implementation: {impl_path}")


def main():
    parser = argparse.ArgumentParser(
        description="Generate C API headers and implementations from OpenSpec YAML specifications"
    )
    parser.add_argument(
        "--spec-dir",
        required=False,
        help="Directory containing OpenSpec spec files (default: openspec/specs/api/core)"
    )
    parser.add_argument(
        "--output-dir",
        required=False,
        help="Output directory for generated C headers (default: include/firebolt/c)"
    )
    parser.add_argument(
        "--impl-dir",
        required=False,
        help="Output directory for generated C implementations (default: src/c)"
    )
    parser.add_argument(
        "--extension",
        action="store_true",
        help="Generate extension headers (uses extension namespace and paths)"
    )
    args = parser.parse_args()
    
    # Set default paths based on --extension flag
    if args.extension:
        spec_dir_default = "openspec/specs/api/extension"
        output_dir_default = "include/firebolt/c/extension"
    else:
        spec_dir_default = "openspec/specs/api/core"
        output_dir_default = "include/firebolt/c"
    
    impl_dir_default = "src/c"
    
    spec_dir = Path(args.spec_dir) if args.spec_dir else Path(spec_dir_default)
    output_dir = Path(args.output_dir) if args.output_dir else Path(output_dir_default)
    impl_dir = Path(args.impl_dir) if args.impl_dir else Path(impl_dir_default)
    is_extension = args.extension
    
    # Ensure output directories exist
    output_dir.mkdir(parents=True, exist_ok=True)
    impl_dir.mkdir(parents=True, exist_ok=True)
    
    # Discover all spec files
    spec_files = list(spec_dir.glob("spec.md")) + list(spec_dir.glob("*/spec.md"))
    
    print(f"Found {len(spec_files)} spec files")
    
    # Process each module
    for spec_path in spec_files:
        print(f"\nProcessing: {spec_path}")
        
        # Parse spec
        module = parse_spec_file(spec_path)
        if not module:
            print(f"  Skipping: Could not parse spec")
            continue
        
        # Filter by platform
        if not filter_by_platform(module):
            print(f"  Skipping: Platform is {module.get('platform')} (only native/both)")
            continue
        
        print(f"  Module: {module.get('module')}")
        print(f"  Platform: {module.get('platform')}")
        
        # Generate C header only (implementations generated by tools/generate_c_implementations.py)
        generate_c_header(module, output_dir)
        
        # Note: C implementation generation is handled by tools/generate_c_implementations.py
    
    print(f"\nC API generation complete!")
    print(f"C headers generated to: {output_dir}")
    print(f"C implementations generated to: {impl_dir}")


if __name__ == "__main__":
    main()
