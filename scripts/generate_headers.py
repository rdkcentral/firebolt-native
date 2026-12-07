#!/usr/bin/env python3
"""
Firebolt API Header Generator

Generates C++ headers from OpenSpec YAML specifications.
"""

import argparse
import os
import sys
from pathlib import Path
from typing import Dict, List, Any, Optional
import yaml
from jinja2 import Environment, FileSystemLoader


# Type mapping from spec types to C++ types
TYPE_MAP = {
    "bool": "bool",
    "boolean": "bool",
    "string": "std::string",
    "integer": "uint64_t",
    "unsigned": "uint64_t",
    "double": "double",
    "number": "double",
}


def sanitize_identifier(wire_value) -> str:
    """
    Convert wire value to safe C++ identifier.
    Example: "app:adult" -> AppAdult, "hdcp2.2" -> Hdcp2_2, 0 -> _0
    """
    # Convert to string if it's not already
    wire_value = str(wire_value)
    
    # Replace non-alphanumeric characters with underscores
    safe = ""
    for i, c in enumerate(wire_value):
        if c.isalnum():
            safe += c.upper() if i == 0 else c
        else:
            safe += "_"
    # Prefix with underscore if starts with digit
    if safe and safe[0].isdigit():
        safe = "_" + safe
    return safe


def strip_event_prefix(event_name: str) -> str:
    """
    Strip the leading "on" prefix from event names.
    Example: "onInterfaceConfigChanged" -> "InterfaceConfigChanged"
    """
    if event_name.startswith("on") and len(event_name) > 2:
        return event_name[2:]
    return event_name


def is_enum_type(type_def: Dict[str, Any], module_types: List[Dict[str, Any]] = None) -> bool:
    """Check if a type definition references an enum type."""
    if module_types is None:
        module_types = []
    
    # Handle references first - check both top-level and nested under "type"
    ref = None
    if "$ref" in type_def:
        ref = type_def["$ref"]
    elif "type" in type_def and isinstance(type_def["type"], dict) and "$ref" in type_def["type"]:
        ref = type_def["type"]["$ref"]
    
    if ref:
        # Handle local references like "#/types/SomeType"
        if ref.startswith("#/types/"):
            type_name = ref.replace("#/types/", "")
            for type_info in module_types:
                if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                    return True
        # Handle shared references
        elif ref.startswith("shared:"):
            type_name = ref.replace("shared:", "")
            for type_info in module_types:
                if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                    return True
    
    return False


def is_enum_array_type(type_def: Dict[str, Any], module_types: List[Dict[str, Any]] = None) -> bool:
    """Check if a type definition references an array of enum types."""
    if module_types is None:
        module_types = []
    
    if not isinstance(type_def, dict):
        return False
    
    if type_def.get("type") != "array":
        return False
    
    items_def = type_def.get("items", {})
    # Handle both string and object formats for items
    if isinstance(items_def, str):
        items_def = {"type": items_def}
    
    ref = items_def.get("$ref", "")
    if ref and ref.startswith("#/types/"):
        type_name = ref.replace("#/types/", "")
        for type_info in module_types:
            if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                return True
    
    return False


def map_type(type_def: Dict[str, Any], required: bool = True, module_types: List[Dict[str, Any]] = None, parent_name: str = None, field_name: str = None) -> str:
    """Map spec type definition to C++ type."""
    if type_def is None:
        return "void"
    
    if module_types is None:
        module_types = []
    
    # Handle references first - check both top-level and nested under "type"
    ref = None
    if "$ref" in type_def:
        ref = type_def["$ref"]
    elif "type" in type_def and isinstance(type_def["type"], dict) and "$ref" in type_def["type"]:
        ref = type_def["type"]["$ref"]
    
    if ref:
        # Handle local references like "#/types/SomeType"
        if ref.startswith("#/types/"):
            type_name = ref.replace("#/types/", "")
            cpp_type = sanitize_identifier(type_name)
        # Handle shared references
        elif ref.startswith("shared:"):
            type_name = ref.replace("shared:", "")
            cpp_type = f"shared::{sanitize_identifier(type_name)}"
        else:
            cpp_type = sanitize_identifier(ref)
        
        # Wrap in std::optional if not required
        if not required:
            return f"std::optional<{cpp_type}>"
        return cpp_type
    
    # Handle primitive types
    if "type" in type_def:
        primitive = type_def["type"]
        if isinstance(primitive, str) and primitive in TYPE_MAP:
            cpp_type = TYPE_MAP[primitive]
            # Wrap in std::optional if not required
            if not required:
                return f"std::optional<{cpp_type}>"
            return cpp_type
        elif primitive == "array":
            # Array type - items are always required (the array itself is optional, not the items)
            items_def = type_def.get("items", {"type": "string"})
            # Handle both string and object formats for items
            if isinstance(items_def, str):
                items_def = {"type": items_def}
            item_type = map_type(items_def, True, module_types)
            cpp_type = f"std::vector<{item_type}>"
            # Wrap in std::optional if not required
            if not required:
                return f"std::optional<{cpp_type}>"
            return cpp_type
        elif primitive == "object":
            # Object type - check if it has inline properties
            if "properties" in type_def and type_def["properties"] and parent_name and field_name:
                # Inline object definition - generate nested struct name
                cpp_type = get_nested_object_name(parent_name, field_name)
            elif "properties" in type_def and type_def["properties"]:
                # Top-level object with properties - generate a struct based on context
                # This will be handled by the caller generating result/payload models
                cpp_type = "FireboltObject"  # Placeholder, will be replaced with actual struct name
            else:
                # Plain object without properties - use FireboltObject
                cpp_type = "FireboltObject"
            # Wrap in std::optional if not required
            if not required:
                return f"std::optional<{cpp_type}>"
            return cpp_type
    
    cpp_type = "std::string"  # Default fallback
    # Wrap in std::optional if not required
    if not required:
        return f"std::optional<{cpp_type}>"
    return cpp_type


def map_result_type(type_def: Dict[str, Any], module_types: List[Dict[str, Any]] = None) -> str:
    """Map spec type definition to C++ type for result types (converts enums to strings)."""
    if type_def is None:
        return "void"
    
    if module_types is None:
        module_types = []
    
    # Handle null/void type - return void
    if type_def.get("type") == "null" or type_def.get("type") == "void":
        return "void"
    
    # Handle references first - check both top-level and nested under "type"
    ref = None
    if "$ref" in type_def:
        ref = type_def["$ref"]
    elif "type" in type_def and isinstance(type_def["type"], dict) and "$ref" in type_def["type"]:
        ref = type_def["type"]["$ref"]
    
    if ref:
        # Handle local references like "#/types/SomeType"
        if ref.startswith("#/types/"):
            type_name = ref.replace("#/types/", "")
            # Check if this is an enum type - if so, return std::string
            is_enum = False
            for type_info in module_types:
                if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                    is_enum = True
                    break
            
            if is_enum:
                # Return std::string for enums - caller will convert using enum helpers
                return "std::string"
            else:
                cpp_type = sanitize_identifier(type_name)
        # Handle shared references
        elif ref.startswith("shared:"):
            type_name = ref.replace("shared:", "")
            # Check if this is an enum type - if so, return std::string
            is_enum = False
            for type_info in module_types:
                if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                    is_enum = True
                    break
            
            if is_enum:
                # Return std::string for enums - caller will convert using shared enum helpers
                return "std::string"
            else:
                cpp_type = f"shared::{sanitize_identifier(type_name)}"
        else:
            cpp_type = sanitize_identifier(ref)
        
        return cpp_type
    
    # Handle primitive types
    if "type" in type_def:
        primitive = type_def["type"]
        if isinstance(primitive, str) and primitive in TYPE_MAP:
            return TYPE_MAP[primitive]
        elif primitive == "array":
            items_def = type_def.get("items", {"type": "string"})
            # Handle both string and object formats for items
            if isinstance(items_def, str):
                items_def = {"type": items_def}
            item_type = map_type(items_def, True, module_types)
            return f"std::vector<{item_type}>"
    
    return "std::string"  # Default fallback


def get_param_type_def(param: Dict[str, Any]) -> Dict[str, Any]:
    """Get type definition from a parameter."""
    if "type" in param:
        type_value = param["type"]
        if isinstance(type_value, str):
            return {"type": type_value}
        else:
            return type_value
    elif "$ref" in param:
        return param
    else:
        return {"type": "string"}


def generate_params(params: List[Dict[str, Any]], module_types: List[Dict[str, Any]] = None, request_model_name: str = None) -> str:
    """Generate parameter list for method signature."""
    if not params:
        return ""
    
    # If there's more than 1 parameter and we have a request model name, use the request object
    if len(params) > 1 and request_model_name:
        return f"const {request_model_name}& params"
    
    # Single parameter or no request model - use individual parameters
    param_strs = []
    for param in params:
        param_name = param["name"]
        # Handle both string type and dict type
        if "type" in param:
            type_value = param["type"]
            if isinstance(type_value, str):
                param_type_def = {"type": type_value}
            else:
                param_type_def = type_value
        elif "$ref" in param:
            param_type_def = param
        else:
            param_type_def = {"type": "string"}
        
        required = param.get("required", True)
        
        # Check if this is an inline object with properties
        # Check both param_type_def and the original param for properties
        has_properties = "properties" in param_type_def and param_type_def["properties"]
        if not has_properties and "properties" in param:
            has_properties = param["properties"]
            
        if param_type_def.get("type") == "object" and has_properties and request_model_name:
            # Use the nested struct name for inline objects
            nested_name = get_nested_object_name(request_model_name, param_name)
            if required:
                param_type = nested_name
            else:
                param_type = f"std::optional<{nested_name}>"
        else:
            param_type = map_type(param_type_def, required, module_types)
        
        # Add default value for optional parameters
        if not required:
            param_strs.append(f"{param_type} {param_name} = std::nullopt")
        else:
            param_strs.append(f"{param_type} {param_name}")
    
    return ", ".join(param_strs)


def format_constraint(constraints: Optional[Dict[str, Any]]) -> str:
    """Format constraint comment from constraint dict."""
    if not constraints:
        return ""
    parts = []
    if "minimum" in constraints:
        parts.append(f"minimum={constraints['minimum']}")
    if "maximum" in constraints:
        parts.append(f"maximum={constraints['maximum']}")
    if "minLength" in constraints:
        parts.append(f"minLength={constraints['minLength']}")
    if "maxLength" in constraints:
        parts.append(f"maxLength={constraints['maxLength']}")
    if "pattern" in constraints:
        parts.append(f"pattern={constraints['pattern']}")
    return ", ".join(parts) if parts else ""


def parse_spec_file(spec_path: Path) -> Dict[str, Any]:
    """Parse a spec.md file and extract its contents."""
    with open(spec_path, 'r') as f:
        content = f.read()
    
    # Split YAML frontmatter from markdown
    if content.startswith('---'):
        parts = content.split('---', 2)
        if len(parts) >= 3:
            yaml_content = parts[1]
            return yaml.safe_load(yaml_content)
    
    return {}


def has_shared_types(module: Dict[str, Any]) -> bool:
    """Check if a module uses any shared types."""
    types = module.get("types", [])
    actions = module.get("actions", [])
    properties = module.get("properties", [])
    events = module.get("events", [])
    
    def check_for_shared_ref(obj):
        """Recursively check for shared: references."""
        if isinstance(obj, dict):
            if "$ref" in obj and obj["$ref"].startswith("shared:"):
                return True
            if "type" in obj and isinstance(obj["type"], dict) and "$ref" in obj["type"] and obj["type"]["$ref"].startswith("shared:"):
                return True
            for value in obj.values():
                if check_for_shared_ref(value):
                    return True
        elif isinstance(obj, list):
            for item in obj:
                if check_for_shared_ref(item):
                    return True
        return False
    
    # Check types
    for type_def in types:
        if check_for_shared_ref(type_def):
            return True
    
    # Check actions
    for action in actions:
        if check_for_shared_ref(action):
            return True
    
    # Check properties
    for prop in properties:
        if check_for_shared_ref(prop):
            return True
    
    # Check events
    for event in events:
        if check_for_shared_ref(event):
            return True
    
    return False


def filter_by_platform(module: Dict[str, Any]) -> bool:
    """Filter module by platform - return True if should process."""
    platform = module.get("platform", "both")
    return platform in ["native", "both"]


def filter_api_by_platform(api: Dict[str, Any], module_platform: str) -> bool:
    """Filter API by platform - return True if should process."""
    api_platform = api.get("platform", module_platform)
    return api_platform in ["native", "both"]


def generate_header(module: Dict[str, Any], output_dir: Path, is_extension: bool = False) -> None:
    """Generate C++ header for a module."""
    module_name = module["module"]
    module_lower = module_name.lower()
    
    # Setup Jinja2 environment
    env = Environment(loader=FileSystemLoader(os.path.dirname(os.path.abspath(__file__))))
    
    # Check if module uses shared types
    uses_shared = has_shared_types(module)
    
    # Generate model types
    types_code = generate_model_types(module)
    
    # Generate request models for actions with parameters
    request_models_code = ""
    # Generate result models for actions with complex results
    result_models_code = ""
    # Generate payload models for events with complex payloads
    payload_models_code = ""
    
    module_types = module.get("types", [])
    for action in module.get("actions", []):
        if not filter_api_by_platform(action, module.get("platform", "both")):
            continue
        action_name = action["name"]
        params = action.get("params", [])
        if params:
            request_model = generate_request_model(action_name, params, module_types)
            request_models_code += request_model
        
        # Generate result model if result is a complex object
        result_def = action.get("result")
        if result_def is None:
            result_def = {"type": "void"}
        if result_def.get("type") == "object" and "properties" in result_def and result_def["properties"]:
            result_model_name = sanitize_identifier(action_name) + "Result"
            result_model = generate_result_model(result_model_name, result_def, module_types)
            result_models_code += result_model

    # Generate result models for properties
    for prop in module.get("properties", []):
        if not filter_api_by_platform(prop, module.get("platform", "both")):
            continue
        result_def = prop.get("result")
        if result_def is None:
            result_def = {"type": "string"}
        if result_def.get("type") == "object" and "properties" in result_def and result_def["properties"]:
            result_model_name = get_result_model_name(prop["name"])
            result_model = generate_result_model(result_model_name, result_def, module_types)
            result_models_code += result_model

    # Generate payload models for events
    for event in module.get("events", []):
        if not filter_api_by_platform(event, module.get("platform", "both")):
            continue
        event_name = event["name"]
        payload_def = event.get("payload")
        if payload_def is None:
            payload_def = {"type": "object"}
        if payload_def.get("type") == "object" and "properties" in payload_def and payload_def["properties"]:
            payload_model_name = sanitize_identifier(strip_event_prefix(event_name)) + "Payload"
            payload_model = generate_payload_model(payload_model_name, payload_def, module_types)
            payload_models_code += payload_model
    
    # Combine types, request models, result models, and payload models
    if request_models_code:
        types_code = types_code + "\n" + request_models_code
    if result_models_code:
        types_code = types_code + "\n" + result_models_code
    if payload_models_code:
        types_code = types_code + "\n" + payload_models_code
    
    # Generate interface and implementation
    interface_code = generate_interface(module, module_lower, module_types)
    implementation_code = generate_implementation(module, module_lower, module_types)
    
    # Add Shared.h include if needed
    shared_include = ""
    if uses_shared:
        shared_include = "#include <firebolt/core/Shared.h>\n"
    
    # Combine into header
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

#pragma once

#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltModel.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>
{shared_include}
namespace firebolt {{
namespace {"extension" if is_extension else "core"} {{
namespace {module_lower} {{

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

{types_code}

{interface_code}

{implementation_code}

inline I{module_name}& {module_name}Interface(core::FireboltClient& client)
{{
    return client.GetInterface<{module_name}>();
}}

}} // namespace {module_lower}
}} // namespace {"extension" if is_extension else "core"}
}} // namespace firebolt
"""
    
    # Write header file
    if is_extension:
        # Use nested structure: include/firebolt/extension/<Module>/<module>.h
        output_path = output_dir / module_name / f"{module_lower}.h"
        output_path.parent.mkdir(parents=True, exist_ok=True)
    else:
        # Use flat structure: include/firebolt/core/<Module>.h
        output_path = output_dir / f"{module_name}.h"
    with open(output_path, 'w') as f:
        f.write(header_content)
    
    print(f"Generated header: {output_path}")


def generate_model_types(module: Dict[str, Any]) -> str:
    """Generate model type code (enums and structs)."""
    types = module.get("types", [])
    module_name = module.get("module", "")
    code_lines = []
    
    # Use module types for reference checking
    module_types = types
    
    # Skip internal types for shared module
    skipped_types = {"ListenResponse", "FireboltError"}
    
    # Separate enums and objects
    enum_types = []
    object_types = []
    
    for type_def in types:
        name = type_def["name"]
        
        # Skip internal types for shared module
        if module_name == "Shared" and name in skipped_types:
            continue
        
        kind = type_def.get("kind", "object")
        
        if kind == "enum":
            enum_types.append(type_def)
        elif kind == "object":
            object_types.append(type_def)
    
    # Emit enums first (to avoid forward reference issues)
    for type_def in enum_types:
        name = type_def["name"]
        code_lines.append(f"enum class {name} {{")
        for value in type_def.get("values", []):
            wire_id = value["id"]
            safe_id = sanitize_identifier(wire_id)
            code_lines.append(f"    {safe_id},  // {value['description']}")
        code_lines.append("};")
        code_lines.append("")
    
    # Generate enum helpers right after enums (before structs)
    # First, collect which enums are used in array event payloads
    enums_needing_vector_helpers = set()
    for event in module.get("events", []):
        payload_def = event.get("payload", {})
        if is_enum_array_type(payload_def, module_types):
            items_def = payload_def.get("items", {})
            if isinstance(items_def, str):
                items_def = {"type": items_def}
            ref = items_def.get("$ref", "")
            if ref and ref.startswith("#/types/"):
                enum_name = ref.replace("#/types/", "")
                enums_needing_vector_helpers.add(enum_name)
    
    for type_def in enum_types:
        name = type_def["name"]
        values = type_def.get("values", [])
        generate_vector_helpers = name in enums_needing_vector_helpers
        code_lines.append(generate_enum_helper(name, values, generate_vector_helpers))
    
    # First pass: collect inline object definitions from type properties
    nested_objects = []
    for type_def in object_types:
        parent_name = type_def["name"]
        for prop in type_def.get("properties", []):
            if prop.get("type") == "object" and "properties" in prop and prop["properties"]:
                nested_name = get_nested_object_name(parent_name, prop["name"])
                nested_objects.append({
                    "name": nested_name,
                    "type_def": prop
                })
    
    # Generate nested structs first
    for nested in nested_objects:
        nested_name = nested["name"]
        nested_type_def = nested["type_def"]
        code_lines.append(f"struct {nested_name} {{")
        for prop in nested_type_def.get("properties", []):
            prop_name = prop["name"]
            prop_required = prop.get("required", True)
            prop_type = map_type(prop, prop_required, module_types)
            constraint = format_constraint(prop)
            constraint_comment = f"  // Constraints: {constraint}" if constraint else ""
            code_lines.append(f"    {prop_type} {prop_name};{constraint_comment}")
        code_lines.append("")
        
        # Generate write method for nested struct
        write_body = generate_write_method(nested_type_def, "        ", module_types)
        code_lines.append("    void write(FireboltObject& object) const {")
        code_lines.append(write_body)
        code_lines.append("    }")
        code_lines.append("")
        
        # Generate read method for nested struct
        read_body = generate_read_method(nested_type_def, "        ", module_types)
        code_lines.append("    void read(const FireboltObject& object) {")
        code_lines.append(read_body)
        code_lines.append("    }")
        code_lines.append("};")
        code_lines.append("")
    
    # Emit objects second
    for type_def in object_types:
        parent_name = type_def["name"]
        code_lines.append(f"struct {parent_name} : public FireboltModel<{parent_name}> {{")
        for prop in type_def.get("properties", []):
            prop_name = prop["name"]
            # Map 'default' wire key to 'defaultValue' C++ member name
            cpp_member_name = "defaultValue" if prop_name == "default" else prop_name
            # Check if this is an inline object with properties
            if prop.get("type") == "object" and "properties" in prop and prop["properties"]:
                nested_name = get_nested_object_name(parent_name, prop_name)
                required = prop.get("required", True)
                if required:
                    prop_type = nested_name
                else:
                    prop_type = f"std::optional<{nested_name}>"
            else:
                required = prop.get("required", True)
                prop_type = map_type(prop, required, module_types)
            constraint = format_constraint(prop)
            constraint_comment = f"  // Constraints: {constraint}" if constraint else ""
            code_lines.append(f"    {prop_type} {cpp_member_name};{constraint_comment}")
        code_lines.append("")
        write_body = generate_write_method(type_def, "        ", module_types, parent_name)
        code_lines.append(f"    void write(FireboltObject& object) const {{")
        code_lines.append(write_body)
        code_lines.append("    }")
        code_lines.append("")
        read_body = generate_read_method(type_def, "        ", module_types, parent_name)
        code_lines.append(f"    void read(const FireboltObject& object) {{")
        code_lines.append(read_body)
        code_lines.append("    }")
        code_lines.append("};")
        code_lines.append("")
    
    return "\n".join(code_lines)


def generate_enum_helper(enum_name: str, values: List[Dict[str, Any]], generate_vector_helpers: bool = False) -> str:
    """Generate enum toString/fromString helper functions."""
    code_lines = []
    
    # Check if all enum IDs are numeric (actual int/float types, not string types with numeric content)
    all_numeric = all(isinstance(value["id"], (int, float)) for value in values)
    
    if all_numeric:
        # Generate numeric toInt/fromInt helpers
        code_lines.append(f"inline static int {enum_name}ToInt({enum_name} value) {{")
        code_lines.append("    switch (value) {")
        for value in values:
            wire_id = value["id"]
            safe_id = sanitize_identifier(wire_id)
            code_lines.append(f"        case {enum_name}::{safe_id}: return {wire_id};")
        code_lines.append("    }")
        code_lines.append(f"    return {values[0]['id']};  // default")
        code_lines.append("}")
        code_lines.append("")
        
        code_lines.append(f"inline static {enum_name} {enum_name}FromInt(int num) {{")
        for value in values:
            wire_id = value["id"]
            safe_id = sanitize_identifier(wire_id)
            code_lines.append(f"    if (num == {wire_id}) return {enum_name}::{safe_id};")
        safe_default = sanitize_identifier(values[0]["id"])
        code_lines.append(f"    return {enum_name}::{safe_default};  // default")
        code_lines.append("}")
        code_lines.append("")
    else:
        # Generate toString/fromString helpers
        code_lines.append(f"inline static std::string {enum_name}ToString({enum_name} value) {{")
        code_lines.append("    switch (value) {")
        for value in values:
            wire_id = value["id"]
            safe_id = sanitize_identifier(wire_id)
            code_lines.append(f"        case {enum_name}::{safe_id}: return \"{wire_id}\";")
        code_lines.append("    }")
        code_lines.append(f"    return \"{values[0]['id']}\";  // default")
        code_lines.append("}")
        code_lines.append("")
        
        code_lines.append(f"inline static {enum_name} {enum_name}FromString(const std::string& str) {{")
        for value in values:
            wire_id = value["id"]
            safe_id = sanitize_identifier(wire_id)
            code_lines.append(f"    if (str == \"{wire_id}\") return {enum_name}::{safe_id};")
        safe_default = sanitize_identifier(values[0]["id"])
        code_lines.append(f"    return {enum_name}::{safe_default};  // default")
        code_lines.append("}")
        code_lines.append("")
        
        # Only generate vector helpers if this enum is used in array event payloads
        if generate_vector_helpers:
            # Generate string array to enum array conversion helper
            code_lines.append(f"inline static std::vector<{enum_name}> {enum_name}VectorFromStringArray(const std::vector<std::string>& str_array) {{")
            code_lines.append(f"    std::vector<{enum_name}> result;")
            code_lines.append(f"    result.reserve(str_array.size());")
            code_lines.append(f"    for (const auto& str : str_array) {{")
            code_lines.append(f"        result.push_back({enum_name}FromString(str));")
            code_lines.append(f"    }}")
            code_lines.append(f"    return result;")
            code_lines.append("}")
            code_lines.append("")
            
            # Generate enum array to string array conversion helper
            code_lines.append(f"inline static std::vector<std::string> {enum_name}ToStringArray(const std::vector<{enum_name}>& enum_array) {{")
            code_lines.append(f"    std::vector<std::string> result;")
            code_lines.append(f"    result.reserve(enum_array.size());")
            code_lines.append(f"    for (const auto& val : enum_array) {{")
            code_lines.append(f"        result.push_back({enum_name}ToString(val));")
            code_lines.append(f"    }}")
            code_lines.append(f"    return result;")
            code_lines.append("}")
            code_lines.append("")
    
    return "\n".join(code_lines)


def is_enum_numeric(enum_name: str, module_types: List[Dict[str, Any]]) -> bool:
    """Check if an enum has numeric IDs (int/float types, not string types with numeric content)."""
    for type_info in module_types:
        if type_info.get("name") == enum_name and type_info.get("kind") == "enum":
            values = type_info.get("values", [])
            # Only return true if ALL values are actual numeric types (int or float)
            # String types that happen to contain numbers (like "0", "1") should be treated as strings
            return all(isinstance(value["id"], (int, float)) for value in values)
    return False


def generate_write_method(type_def: Dict[str, Any], indent: str = "        ", module_types: List[Dict[str, Any]] = None, parent_name: str = None) -> str:
    """Generate write() method implementation body for a model type."""
    code_lines = []
    
    for prop in type_def.get("properties", []):
        prop_name = prop["name"]
        # Map 'default' wire key to 'defaultValue' C++ member name
        cpp_member_name = "defaultValue" if prop_name == "default" else prop_name
        prop_type_def = prop
        required = prop.get("required", True)
        
        # Handle optional fields
        original_indent = indent
        if not required:
            code_lines.append(f"{indent}if ({cpp_member_name}.has_value()) {{")
            indent = indent + "    "
        
        # Generate the set call based on type
        ref = None
        if "$ref" in prop_type_def:
            ref = prop_type_def["$ref"]
        elif "type" in prop_type_def and isinstance(prop_type_def["type"], dict) and "$ref" in prop_type_def["type"]:
            ref = prop_type_def["type"]["$ref"]
        
        # Check if this is a shared type by looking at the mapped type
        prop_type = map_type(prop_type_def, required, module_types)
        # Strip optional wrapper for shared check
        base_type = prop_type.replace("std::optional<", "").replace(">", "")
        is_shared = base_type and "shared::" in base_type
        
        if ref:
            # Reference type (enum or object)
            if ref.startswith("#/types/"):
                type_name = ref.replace("#/types/", "")
                cpp_type = sanitize_identifier(type_name)
                # Check if this is an enum or object
                is_enum = False
                for type_info in module_types:
                    if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                        is_enum = True
                        break
                
                value_ref = f"{cpp_member_name}.value()" if not required else cpp_member_name
                if is_enum:
                    # Check if this is a numeric enum
                    if is_enum_numeric(type_name, module_types):
                        code_lines.append(f"{indent}object.set<int>(\"{prop_name}\", {cpp_type}ToInt({value_ref}));")
                    else:
                        code_lines.append(f"{indent}object.set<std::string>(\"{prop_name}\", {cpp_type}ToString({value_ref}));")
                else:
                    # Object type - create nested object, write to it, then setObject
                    nested_var = f"nested_{prop_name}"
                    code_lines.append(f"{indent}FireboltObject {nested_var};")
                    code_lines.append(f"{indent}{value_ref}.write({nested_var});")
                    code_lines.append(f"{indent}object.setObject(\"{prop_name}\", {nested_var});")
            elif ref.startswith("shared:"):
                type_name = ref.replace("shared:", "")
                cpp_type = sanitize_identifier(type_name)
                value_ref = f"{prop_name}.value()" if not required else prop_name
                code_lines.append(f"{indent}object.set<std::string>(\"{prop_name}\", shared::{cpp_type}ToString({value_ref}));")
        elif prop_type_def.get("type") == "object" and "properties" in prop_type_def and prop_type_def["properties"] and parent_name:
            # Inline object with properties - create nested object, write to it, then setObject
            nested_name = get_nested_object_name(parent_name, prop_name)
            value_ref = f"{cpp_member_name}.value()" if not required else cpp_member_name
            nested_var = f"nested_{prop_name}"
            code_lines.append(f"{indent}FireboltObject {nested_var};")
            code_lines.append(f"{indent}{value_ref}.write({nested_var});")
            code_lines.append(f"{indent}object.setObject(\"{prop_name}\", {nested_var});")
        elif prop_type_def.get("type") == "object":
            # Plain object type (FireboltObject) - use setObject
            value_ref = f"{cpp_member_name}.value()" if not required else cpp_member_name
            code_lines.append(f"{indent}object.setObject(\"{prop_name}\", {value_ref});")
        elif is_shared:
            # Shared type detected from mapped type (fallback for nested refs)
            # Handle optional wrapper
            base_type = prop_type.replace("std::optional<", "").replace(">", "")
            type_name = base_type.replace("shared::", "")
            value_ref = f"{cpp_member_name}.value()" if not required else cpp_member_name
            code_lines.append(f"{indent}object.set<std::string>(\"{prop_name}\", shared::{type_name}ToString({value_ref}));")
        else:
            # Primitive type
            primitive = prop_type_def.get("type", "string")
            if primitive == "bool" or primitive == "boolean":
                value_ref = f"{cpp_member_name}.value()" if not required else cpp_member_name
                code_lines.append(f"{indent}object.set<bool>(\"{prop_name}\", {value_ref});")
            elif primitive == "string":
                value_ref = f"{cpp_member_name}.value()" if not required else cpp_member_name
                code_lines.append(f"{indent}object.set<std::string>(\"{prop_name}\", {value_ref});")
            elif primitive == "unsigned":
                value_ref = f"{cpp_member_name}.value()" if not required else cpp_member_name
                code_lines.append(f"{indent}object.set<uint64_t>(\"{prop_name}\", {value_ref});")
            elif primitive == "integer":
                value_ref = f"{cpp_member_name}.value()" if not required else cpp_member_name
                code_lines.append(f"{indent}object.set<int64_t>(\"{prop_name}\", {value_ref});")
            elif primitive == "double":
                value_ref = f"{cpp_member_name}.value()" if not required else cpp_member_name
                code_lines.append(f"{indent}object.set<double>(\"{prop_name}\", {value_ref});")
            elif primitive == "number":
                value_ref = f"{cpp_member_name}.value()" if not required else cpp_member_name
                code_lines.append(f"{indent}object.set<double>(\"{prop_name}\", {value_ref});")
            elif primitive == "array":
                # Array type - items are always required (the array itself is optional, not the items)
                items_def = prop_type_def.get('items', {'type': 'string'})
                # Handle both string and object formats for items
                if isinstance(items_def, str):
                    items_def = {"type": items_def}
                item_type = map_type(items_def, True, module_types)
                value_ref = f"{cpp_member_name}.value()" if not required else cpp_member_name
                
                # Check if the array items are an enum type
                items_ref = items_def.get('$ref', '')
                is_enum_array = False
                enum_name = None
                if items_ref and items_ref.startswith('#/types/'):
                    enum_name = items_ref.replace('#/types/', '')
                    for type_info in module_types:
                        if type_info.get('name') == enum_name and type_info.get('kind') == 'enum':
                            is_enum_array = True
                            break
                
                if is_enum_array:
                    # Use enum array to string array conversion
                    code_lines.append(f"{indent}object.set<std::vector<std::string>>(\"{prop_name}\", {enum_name}ToStringArray({value_ref}));")
                else:
                    code_lines.append(f"{indent}object.set<std::vector<{item_type}>>(\"{prop_name}\", {value_ref});")
            else:
                value_ref = f"{prop_name}.value()" if not required else prop_name
                code_lines.append(f"{indent}object.set<std::string>(\"{prop_name}\", {value_ref});")
        
        # Restore indent and close optional block
        if not required:
            indent = original_indent
            code_lines.append(f"{indent}}}")
    
    return "\n".join(code_lines)


def generate_read_method(type_def: Dict[str, Any], indent: str = "        ", module_types: List[Dict[str, Any]] = None, parent_name: str = None) -> str:
    """Generate read() method implementation body for a model type."""
    code_lines = []
    
    for prop in type_def.get("properties", []):
        prop_name = prop["name"]
        # Map 'default' wire key to 'defaultValue' C++ member name
        cpp_member_name = "defaultValue" if prop_name == "default" else prop_name
        prop_type_def = prop
        required = prop.get("required", True)
        
        # Check if field exists before reading
        code_lines.append(f"{indent}if (object.has(\"{prop_name}\")) {{")
        
        # Generate the get call based on type
        ref = None
        if "$ref" in prop_type_def:
            ref = prop_type_def["$ref"]
        elif "type" in prop_type_def and isinstance(prop_type_def["type"], dict) and "$ref" in prop_type_def["type"]:
            ref = prop_type_def["type"]["$ref"]
        
        # Check if this is a shared type by looking at the mapped type
        prop_type = map_type(prop_type_def, required, module_types)
        # Strip optional wrapper for shared check
        base_type = prop_type.replace("std::optional<", "").replace(">", "")
        is_shared = base_type and "shared::" in base_type
        
        if ref:
            # Reference type (enum or object)
            if ref.startswith("#/types/"):
                type_name = ref.replace("#/types/", "")
                cpp_type = sanitize_identifier(type_name)
                # Check if this is an enum or object
                is_enum = False
                for type_info in module_types:
                    if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                        is_enum = True
                        break
                
                if is_enum:
                    # Check if this is a numeric enum
                    if is_enum_numeric(type_name, module_types):
                        code_lines.append(f"{indent}    {prop_name} = {cpp_type}FromInt(object.get<int>(\"{prop_name}\"));")
                    else:
                        code_lines.append(f"{indent}    {prop_name} = {cpp_type}FromString(object.get<std::string>(\"{prop_name}\"));")
                else:
                    # Object type - use read method on nested object
                    if not required:
                        code_lines.append(f"{indent}    {cpp_member_name}.emplace().read(object.getObject(\"{prop_name}\"));")
                    else:
                        code_lines.append(f"{indent}    {cpp_member_name}.read(object.getObject(\"{prop_name}\"));")
            elif ref.startswith("shared:"):
                type_name = ref.replace("shared:", "")
                cpp_type = sanitize_identifier(type_name)
                code_lines.append(f"{indent}    {cpp_member_name} = shared::{cpp_type}FromString(object.get<std::string>(\"{prop_name}\"));")
        elif prop_type_def.get("type") == "object" and "properties" in prop_type_def and prop_type_def["properties"] and parent_name:
            # Inline object with properties - call its read method on nested object
            if not required:
                code_lines.append(f"{indent}    {cpp_member_name}.emplace().read(object.getObject(\"{prop_name}\"));")
            else:
                code_lines.append(f"{indent}    {cpp_member_name}.read(object.getObject(\"{prop_name}\"));")
        elif prop_type_def.get("type") == "object":
            # Plain object type (FireboltObject) - use getObject
            code_lines.append(f"{indent}    {cpp_member_name} = object.getObject(\"{prop_name}\");")
        elif is_shared:
            # Shared type detected from mapped type (fallback for nested refs)
            # Handle optional wrapper
            base_type = prop_type.replace("std::optional<", "").replace(">", "")
            type_name = base_type.replace("shared::", "")
            code_lines.append(f"{indent}    {cpp_member_name} = shared::{type_name}FromString(object.get<std::string>(\"{prop_name}\"));")
        else:
            # Primitive type
            primitive = prop_type_def.get("type", "string")
            if primitive == "bool" or primitive == "boolean":
                code_lines.append(f"{indent}    {cpp_member_name} = object.get<bool>(\"{prop_name}\");")
            elif primitive == "string":
                code_lines.append(f"{indent}    {cpp_member_name} = object.get<std::string>(\"{prop_name}\");")
            elif primitive == "unsigned":
                code_lines.append(f"{indent}    {cpp_member_name} = object.get<uint64_t>(\"{prop_name}\");")
            elif primitive == "integer":
                code_lines.append(f"{indent}    {cpp_member_name} = object.get<int64_t>(\"{prop_name}\");")
            elif primitive == "double":
                code_lines.append(f"{indent}    {cpp_member_name} = object.get<double>(\"{prop_name}\");")
            elif primitive == "number":
                code_lines.append(f"{indent}    {cpp_member_name} = object.get<double>(\"{prop_name}\");")
            elif primitive == "array":
                # Array type
                items_def = prop_type_def.get("items", {"type": "string"})
                # Handle both string and object formats for items
                if isinstance(items_def, str):
                    items_def = {"type": items_def}
                item_type = map_type(items_def, True)
                
                # Check if the array items are an enum type
                items_ref = items_def.get('$ref', '')
                is_enum_array = False
                enum_name = None
                if items_ref and items_ref.startswith('#/types/'):
                    enum_name = items_ref.replace('#/types/', '')
                    for type_info in module_types:
                        if type_info.get('name') == enum_name and type_info.get('kind') == 'enum':
                            is_enum_array = True
                            break
                
                if is_enum_array:
                    # Use string array to enum array conversion
                    code_lines.append(f"{indent}    {cpp_member_name} = {enum_name}VectorFromStringArray(object.get<std::vector<std::string>>(\"{prop_name}\"));")
                else:
                    code_lines.append(f"{indent}    {cpp_member_name} = object.get<std::vector<{item_type}>>(\"{prop_name}\");")
            else:
                code_lines.append(f"{indent}    {cpp_member_name} = object.get<std::string>(\"{prop_name}\");")
        
        code_lines.append(f"{indent}}}")
    
    return "\n".join(code_lines)


def is_primitive_type(type_def: Dict[str, Any]) -> bool:
    """Check if a type definition is a primitive type."""
    if "$ref" in type_def:
        return False  # References are not primitives
    if "type" in type_def:
        primitive = type_def["type"]
        return primitive in ["bool", "string", "unsigned", "double"]
    return False


def get_request_model_name(action_name: str) -> str:
    """Generate request model name from action name."""
    # Capitalize first letter
    return action_name[0].upper() + action_name[1:] + "Params"


def get_nested_object_name(parent_name: str, field_name: str) -> str:
    """Generate nested object struct name from parent and field names."""
    return sanitize_identifier(parent_name) + sanitize_identifier(field_name)


def collect_inline_objects(types: List[Dict[str, Any]], params_list: List[List[Dict[str, Any]]] = None) -> List[Dict[str, Any]]:
    """Collect inline object definitions from types and params."""
    if params_list is None:
        params_list = []
    
    inline_objects = []
    
    # Collect from type definitions
    for type_def in types:
        if type_def.get("kind") == "object":
            for prop in type_def.get("properties", []):
                if prop.get("type") == "object" and "properties" in prop and prop["properties"]:
                    inline_objects.append({
                        "parent_name": type_def["name"],
                        "field_name": prop["name"],
                        "type_def": prop
                    })
    
    # Collect from params
    for params in params_list:
        for param in params:
            if param.get("type") == "object" and "properties" in param and param["properties"]:
                inline_objects.append({
                    "parent_name": "",  # No parent for request model params
                    "field_name": param["name"],
                    "type_def": param
                })
    
    return inline_objects


def generate_result_model(model_name: str, result_def: Dict[str, Any], module_types: List[Dict[str, Any]]) -> str:
    """Generate result model struct for action results with inline properties."""
    code_lines = []
    
    # First pass: collect inline object definitions from result properties
    nested_objects = []
    for prop in result_def.get("properties", []):
        if prop.get("type") == "object" and "properties" in prop and prop["properties"]:
            nested_name = get_nested_object_name(model_name, prop["name"])
            nested_objects.append({
                "name": nested_name,
                "type_def": prop
            })
    
    # Generate nested structs first
    for nested in nested_objects:
        nested_name = nested["name"]
        nested_type_def = nested["type_def"]
        code_lines.append(f"struct {nested_name} {{")
        for prop in nested_type_def.get("properties", []):
            prop_name = prop["name"]
            prop_required = prop.get("required", True)
            prop_type = map_type(prop, prop_required, module_types)
            constraint = format_constraint(prop)
            constraint_comment = f"  // Constraints: {constraint}" if constraint else ""
            code_lines.append(f"    {prop_type} {prop_name};{constraint_comment}")
        code_lines.append("")
        write_body = generate_write_method(nested_type_def, "        ", module_types)
        code_lines.append("    void write(FireboltObject& object) const {")
        code_lines.append(write_body)
        code_lines.append("    }")
        code_lines.append("")
        read_body = generate_read_method(nested_type_def, "        ", module_types)
        code_lines.append("    void read(const FireboltObject& object) {")
        code_lines.append(read_body)
        code_lines.append("    }")
        code_lines.append("};")
        code_lines.append("")
    
    # Generate main result model
    code_lines.append(f"struct {model_name} : public FireboltModel<{model_name}> {{")
    for prop in result_def.get("properties", []):
        prop_name = prop["name"]
        prop_required = prop.get("required", True)
        # Check if this is an inline object with properties
        if prop.get("type") == "object" and "properties" in prop:
            # Nested object - use the struct name, optional if not required
            nested_name = get_nested_object_name(model_name, prop_name)
            if prop_required:
                prop_type = nested_name
            else:
                prop_type = f"std::optional<{nested_name}>"
        else:
            prop_type = map_type(prop, prop_required, module_types, model_name, prop_name)
        constraint = format_constraint(prop)
        constraint_comment = f"  // Constraints: {constraint}" if constraint else ""
        code_lines.append(f"    {prop_type} {prop_name};{constraint_comment}")
    code_lines.append("")
    write_body = generate_write_method(result_def, "        ", module_types, model_name)
    code_lines.append(f"    void write(FireboltObject& object) const {{")
    code_lines.append(write_body)
    code_lines.append("    }")
    code_lines.append("")
    read_body = generate_read_method(result_def, "        ", module_types, model_name)
    code_lines.append(f"    void read(const FireboltObject& object) {{")
    code_lines.append(read_body)
    code_lines.append("    }")
    code_lines.append("};")
    code_lines.append("")
    
    return "\n".join(code_lines)


def generate_payload_model(model_name: str, payload_def: Dict[str, Any], module_types: List[Dict[str, Any]]) -> str:
    """Generate payload model struct for event payloads with inline properties."""
    code_lines = []
    
    # First pass: collect inline object definitions from payload properties
    nested_objects = []
    for prop in payload_def.get("properties", []):
        if prop.get("type") == "object" and "properties" in prop and prop["properties"]:
            nested_name = get_nested_object_name(model_name, prop["name"])
            nested_objects.append({
                "name": nested_name,
                "type_def": prop
            })
    
    # Generate nested structs first
    for nested in nested_objects:
        nested_name = nested["name"]
        nested_type_def = nested["type_def"]
        code_lines.append(f"struct {nested_name} {{")
        for prop in nested_type_def.get("properties", []):
            prop_name = prop["name"]
            prop_required = prop.get("required", True)
            prop_type = map_type(prop, prop_required, module_types)
            constraint = format_constraint(prop)
            constraint_comment = f"  // Constraints: {constraint}" if constraint else ""
            code_lines.append(f"    {prop_type} {prop_name};{constraint_comment}")
        code_lines.append("")
        write_body = generate_write_method(nested_type_def, "        ", module_types)
        code_lines.append("    void write(FireboltObject& object) const {")
        code_lines.append(write_body)
        code_lines.append("    }")
        code_lines.append("")
        read_body = generate_read_method(nested_type_def, "        ", module_types)
        code_lines.append("    void read(const FireboltObject& object) {")
        code_lines.append(read_body)
        code_lines.append("    }")
        code_lines.append("};")
        code_lines.append("")
    
    # Generate main payload model
    code_lines.append(f"struct {model_name} : public FireboltModel<{model_name}> {{")
    for prop in payload_def.get("properties", []):
        prop_name = prop["name"]
        prop_required = prop.get("required", True)
        # Check if this is an inline object with properties
        if prop.get("type") == "object" and "properties" in prop:
            # Nested object - use the struct name, optional if not required
            nested_name = get_nested_object_name(model_name, prop_name)
            if prop_required:
                prop_type = nested_name
            else:
                prop_type = f"std::optional<{nested_name}>"
        else:
            prop_type = map_type(prop, prop_required, module_types, model_name, prop_name)
        constraint = format_constraint(prop)
        constraint_comment = f"  // Constraints: {constraint}" if constraint else ""
        code_lines.append(f"    {prop_type} {prop_name};{constraint_comment}")
    code_lines.append("")
    write_body = generate_write_method(payload_def, "        ", module_types, model_name)
    code_lines.append(f"    void write(FireboltObject& object) const {{")
    code_lines.append(write_body)
    code_lines.append("    }")
    code_lines.append("")
    read_body = generate_read_method(payload_def, "        ", module_types, model_name)
    code_lines.append(f"    void read(const FireboltObject& object) {{")
    code_lines.append(read_body)
    code_lines.append("    }")
    code_lines.append("};")
    code_lines.append("")
    
    return "\n".join(code_lines)


def get_result_model_name(action_name: str) -> str:
    """Generate result model name from action name."""
    return sanitize_identifier(action_name) + "Result"


def get_payload_model_name(event_name: str) -> str:
    """Generate payload model name from event name."""
    return sanitize_identifier(strip_event_prefix(event_name)) + "Payload"


def generate_request_model(action_name: str, params: List[Dict[str, Any]], module_types: List[Dict[str, Any]]) -> str:
    """Generate request model struct for method parameters with in-class definitions."""
    code_lines = []
    
    param_count = len(params)
    
    if param_count == 0:
        # No request model needed
        return ""
    
    request_model_name = get_request_model_name(action_name)
    
    # First pass: collect inline object definitions from params
    nested_objects = []
    for param in params:
        if param.get("type") == "object" and "properties" in param and param["properties"]:
            nested_name = get_nested_object_name(request_model_name, param["name"])
            nested_objects.append({
                "name": nested_name,
                "type_def": param
            })
    
    # Generate nested structs first
    for nested in nested_objects:
        nested_name = nested["name"]
        nested_type_def = nested["type_def"]
        code_lines.append(f"struct {nested_name} {{")
        for prop in nested_type_def.get("properties", []):
            prop_name = prop["name"]
            prop_required = prop.get("required", True)
            prop_type = map_type(prop, prop_required, module_types)
            constraint = format_constraint(prop)
            constraint_comment = f"  // Constraints: {constraint}" if constraint else ""
            code_lines.append(f"    {prop_type} {prop_name};{constraint_comment}")
        code_lines.append("")
        
        # Generate write method for nested struct
        write_body = generate_write_method(nested_type_def, "        ", module_types)
        code_lines.append("    void write(FireboltObject& object) const {")
        code_lines.append(write_body)
        code_lines.append("    }")
        code_lines.append("")
        
        # Generate read method for nested struct
        read_body = generate_read_method(nested_type_def, "        ", module_types)
        code_lines.append("    void read(const FireboltObject& object) {")
        code_lines.append(read_body)
        code_lines.append("    }")
        code_lines.append("};")
        code_lines.append("")
    
    # Generate main request model - always use named fields
    code_lines.append(f"struct {request_model_name} {{")
    
    for param in params:
        param_name = param["name"]
        # Check if this is an inline object with properties
        if param.get("type") == "object" and "properties" in param and param["properties"]:
            nested_name = get_nested_object_name(request_model_name, param_name)
            required = param.get("required", True)
            if required:
                param_type = nested_name
            else:
                param_type = f"std::optional<{nested_name}>"
        else:
            param_type = map_type(param, param.get("required", True), module_types)
        code_lines.append(f"    {param_type} {param_name};")
    
    code_lines.append("")
    
    # Generate write method in-class
    code_lines.append("    void write(FireboltObject& object) const {")
    for param in params:
        param_name = param["name"]
        param_type_def = param
        required = param.get("required", True)
        
        # Handle optional fields
        original_indent = "        "
        if not required:
            code_lines.append(f"        if ({param_name}.has_value()) {{")
            indent = "            "
        else:
            indent = "        "
        
        # Check for enum references first
        ref = None
        if "$ref" in param_type_def:
            ref = param_type_def["$ref"]
        elif "type" in param_type_def and isinstance(param_type_def["type"], dict) and "$ref" in param_type_def["type"]:
            ref = param_type_def["type"]["$ref"]
        
        if ref:
            if ref.startswith("#/types/"):
                type_name = ref.replace("#/types/", "")
                cpp_type = sanitize_identifier(type_name)
                # Check if this is an enum or object
                is_enum = False
                for type_info in module_types:
                    if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                        is_enum = True
                        break
                
                value_ref = f"{param_name}.value()" if not required else param_name
                if is_enum:
                    # Check if this is a numeric enum
                    if is_enum_numeric(type_name, module_types):
                        code_lines.append(f"{indent}object.set<int>(\"{param_name}\", {cpp_type}ToInt({value_ref}));")
                    else:
                        code_lines.append(f"{indent}object.set<std::string>(\"{param_name}\", {cpp_type}ToString({value_ref}));")
                else:
                    # Object type - create nested object, write to it, then setObject
                    nested_var = f"nested_{param_name}"
                    code_lines.append(f"{indent}FireboltObject {nested_var};")
                    code_lines.append(f"{indent}{value_ref}.write({nested_var});")
                    code_lines.append(f"{indent}object.setObject(\"{param_name}\", {nested_var});")
            elif ref.startswith("shared:"):
                type_name = ref.replace("shared:", "")
                cpp_type = sanitize_identifier(type_name)
                value_ref = f"{param_name}.value()" if not required else param_name
                code_lines.append(f"{indent}object.set<std::string>(\"{param_name}\", shared::{cpp_type}ToString({value_ref}));")
            else:
                # Fallback - treat as string for unknown refs
                value_ref = f"{param_name}.value()" if not required else param_name
                code_lines.append(f"{indent}object.set<std::string>(\"{param_name}\", {value_ref});")
        else:
            # Check if this is an inline object with properties
            is_inline_object = param_type_def.get("type") == "object" and "properties" in param_type_def and param_type_def["properties"]
            if is_inline_object:
                # Inline object - create nested object, write to it, then setObject
                nested_name = get_nested_object_name(request_model_name, param_name)
                value_ref = f"{param_name}.value()" if not required else param_name
                nested_var = f"nested_{param_name}"
                code_lines.append(f"{indent}FireboltObject {nested_var};")
                code_lines.append(f"{indent}{value_ref}.write({nested_var});")
                code_lines.append(f"{indent}object.setObject(\"{param_name}\", {nested_var});")
            elif param_type_def.get("type") == "object":
                # Plain object type (FireboltObject) - use setObject
                value_ref = f"{param_name}.value()" if not required else param_name
                code_lines.append(f"{indent}object.setObject(\"{param_name}\", {value_ref});")
            else:
                # Check if this is a shared type by looking at the mapped type
                param_type = map_type(param_type_def, required, module_types)
                # Strip optional wrapper for shared check
                base_type = param_type.replace("std::optional<", "").replace(">", "")
                is_shared = base_type and "shared::" in base_type
                
                # For primitive types, unwrap optional if needed
                value_ref = f"{param_name}.value()" if not required else param_name
                
                if is_shared:
                    # Shared type detected from mapped type (fallback for nested refs)
                    # Handle optional wrapper
                    base_type = param_type.replace("std::optional<", "").replace(">", "")
                    type_name = base_type.replace("shared::", "")
                    code_lines.append(f"{indent}object.set<std::string>(\"{param_name}\", shared::{type_name}ToString({value_ref}));")
                else:
                    # Primitive type
                    primitive = param_type_def.get("type", "string")
                    if primitive == "bool" or primitive == "boolean":
                        code_lines.append(f"{indent}object.set<bool>(\"{param_name}\", {value_ref});")
                    elif primitive == "string":
                        code_lines.append(f"{indent}object.set<std::string>(\"{param_name}\", {value_ref});")
                    elif primitive == "unsigned":
                        code_lines.append(f"{indent}object.set<uint64_t>(\"{param_name}\", {value_ref});")
                    elif primitive == "integer":
                        code_lines.append(f"{indent}object.set<uint64_t>(\"{param_name}\", {value_ref});")
                    elif primitive == "double":
                        code_lines.append(f"{indent}object.set<double>(\"{param_name}\", {value_ref});")
                    elif primitive == "number":
                        code_lines.append(f"{indent}object.set<double>(\"{param_name}\", {value_ref});")
                    elif primitive == "array":
                        items_def = param_type_def.get("items", {"type": "string"})
                        # Handle both string and object formats for items
                        if isinstance(items_def, str):
                            items_def = {"type": items_def}
                        item_type = map_type(items_def, True, module_types)
                        
                        # Check if the array items are an enum type
                        items_ref = items_def.get('$ref', '')
                        is_enum_array = False
                        enum_name = None
                        if items_ref and items_ref.startswith('#/types/'):
                            enum_name = items_ref.replace('#/types/', '')
                            for type_info in module_types:
                                if type_info.get('name') == enum_name and type_info.get('kind') == 'enum':
                                    is_enum_array = True
                                    break
                        
                        if is_enum_array:
                            # Use enum array to string array conversion
                            code_lines.append(f"{indent}object.set<std::vector<std::string>>(\"{param_name}\", {enum_name}ToStringArray({value_ref}));")
                        else:
                            code_lines.append(f"{indent}object.set<std::vector<{item_type}>>(\"{param_name}\", {value_ref});")
                    else:
                        code_lines.append(f"{indent}object.set<std::string>(\"{param_name}\", {value_ref});")
        
        # Restore indent and close optional block
        if not required:
            indent = original_indent
            code_lines.append(f"{indent}}}")
    
    code_lines.append("    }")
    code_lines.append("")
    
    # Generate read method in-class - always read from named keys
    code_lines.append("    void read(const FireboltObject& object) {")
    for param in params:
        param_name = param["name"]
        param_type_def = param
        code_lines.append(f"        if (object.has(\"{param_name}\")) {{")
        
        if "$ref" in param_type_def:
            # Enum or object reference
            ref = param_type_def["$ref"]
        elif "type" in param_type_def and isinstance(param_type_def["type"], dict) and "$ref" in param_type_def["type"]:
            ref = param_type_def["type"]["$ref"]
        else:
            ref = None
        
        if ref:
            if ref.startswith("#/types/"):
                type_name = ref.replace("#/types/", "")
                cpp_type = sanitize_identifier(type_name)
                # Check if this is an enum or object
                is_enum = False
                for type_info in module_types:
                    if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                        is_enum = True
                        break
                
                if is_enum:
                    # Check if this is a numeric enum
                    if is_enum_numeric(type_name, module_types):
                        code_lines.append(f"            {param_name} = {cpp_type}FromInt(object.get<int>(\"{param_name}\"));")
                    else:
                        code_lines.append(f"            {param_name} = {cpp_type}FromString(object.get<std::string>(\"{param_name}\"));")
                else:
                    # Object type - use read method on nested object
                    code_lines.append(f"            {param_name}.read(object.getObject(\"{param_name}\"));")
            elif ref.startswith("shared:"):
                type_name = ref.replace("shared:", "")
                cpp_type = sanitize_identifier(type_name)
                code_lines.append(f"            {param_name} = shared::{cpp_type}FromString(object.get<std::string>(\"{param_name}\"));")
        else:
            # Check if this is an inline object with properties
            is_inline_object = param_type_def.get("type") == "object" and "properties" in param_type_def and param_type_def["properties"]
            if is_inline_object:
                # Inline object - call its read method on nested object
                code_lines.append(f"            {param_name}.read(object.getObject(\"{param_name}\"));")
            elif param_type_def.get("type") == "object":
                # Plain object type (FireboltObject) - use getObject
                code_lines.append(f"            {param_name} = object.getObject(\"{param_name}\");")
            else:
                # Check if this is a shared type by looking at the mapped type
                param_type = map_type(param_type_def, True, module_types)
                # Strip optional wrapper for shared check
                base_type = param_type.replace("std::optional<", "").replace(">", "")
                is_shared = base_type and "shared::" in base_type
                
                if is_shared:
                    # Shared type detected from mapped type (fallback for nested refs)
                    # Handle optional wrapper
                    base_type = param_type.replace("std::optional<", "").replace(">", "")
                    type_name = base_type.replace("shared::", "")
                    code_lines.append(f"            {param_name} = shared::{type_name}FromString(object.get<std::string>(\"{param_name}\"));")
                else:
                    # Primitive type
                    primitive = param_type_def.get("type", "string")
                    if primitive == "bool" or primitive == "boolean":
                        code_lines.append(f"            {param_name} = object.get<bool>(\"{param_name}\");")
                    elif primitive == "string":
                        code_lines.append(f"            {param_name} = object.get<std::string>(\"{param_name}\");")
                    elif primitive == "unsigned":
                        code_lines.append(f"            {param_name} = object.get<uint64_t>(\"{param_name}\");")
                    elif primitive == "integer":
                        code_lines.append(f"            {param_name} = object.get<uint64_t>(\"{param_name}\");")
                    elif primitive == "double":
                        code_lines.append(f"            {param_name} = object.get<double>(\"{param_name}\");")
                    elif primitive == "number":
                        code_lines.append(f"            {param_name} = object.get<double>(\"{param_name}\");")
                    elif primitive == "array":
                        item_type_def = param_type_def.get("items", {"type": "string"})
                        # Handle both string and object formats for items
                        if isinstance(item_type_def, str):
                            item_type_def = {"type": item_type_def}
                        item_type = map_type(item_type_def, True)
                        
                        # Check if the array items are an enum type
                        items_ref = item_type_def.get('$ref', '')
                        is_enum_array = False
                        enum_name = None
                        if items_ref and items_ref.startswith('#/types/'):
                            enum_name = items_ref.replace('#/types/', '')
                            for type_info in module_types:
                                if type_info.get('name') == enum_name and type_info.get('kind') == 'enum':
                                    is_enum_array = True
                                    break
                        
                        if is_enum_array:
                            # Use string array to enum array conversion
                            code_lines.append(f"            {param_name} = {enum_name}VectorFromStringArray(object.get<std::vector<std::string>>(\"{param_name}\"));")
                        else:
                            code_lines.append(f"            {param_name} = object.get<std::vector<{item_type}>>(\"{param_name}\");")
                    else:
                        code_lines.append(f"            {param_name} = object.get<std::string>(\"{param_name}\");")
        
        code_lines.append("        }")
    
    code_lines.append("    }")
    code_lines.append("};")
    code_lines.append("")
    
    return "\n".join(code_lines)


def generate_interface(module: Dict[str, Any], module_lower: str, module_types: List[Dict[str, Any]]) -> str:
    """Generate interface class code."""
    module_name = module["module"]
    code_lines = [f"class I{module_name} {{"]
    code_lines.append("public:")
    code_lines.append(f"    virtual ~I{module_name}() = default;")
    code_lines.append("")
    
    # Generate methods for properties
    for prop in module.get("properties", []):
        if not filter_api_by_platform(prop, module.get("platform", "both")):
            continue
        prop_name = prop["name"]
        result_def = prop.get("result")
        if result_def is None:
            result_def = {"type": "string"}
        result_type = map_result_type(result_def, module_types)
        # Check if result is a complex object - use result model
        if result_def.get("type") == "object" and "properties" in result_def and result_def["properties"]:
            result_model_name = get_result_model_name(prop_name)
            result_type = result_model_name
        code_lines.append(f"    virtual FireboltOperation<{result_type}> Get{prop_name.capitalize()}() = 0;")
        code_lines.append("")
    
    # Generate methods for actions
    for action in module.get("actions", []):
        if not filter_api_by_platform(action, module.get("platform", "both")):
            continue
        action_name = action["name"]
        result_def = action.get("result")
        if result_def is None:
            result_def = {"type": "void"}
        # Check if result is a complex object - use result model
        if result_def.get("type") == "object" and "properties" in result_def and result_def["properties"]:
            result_model_name = get_result_model_name(action_name)
            result_type = result_model_name
        else:
            result_type = map_result_type(result_def, module_types)
        params = action.get("params", [])
        request_model_name = get_request_model_name(action_name)
        param_str = generate_params(params, module_types, request_model_name)
        code_lines.append(f"    virtual FireboltOperation<{result_type}> {action_name.capitalize()}({param_str}) = 0;")
        code_lines.append("")
    
    # Generate methods for events
    for event in module.get("events", []):
        if not filter_api_by_platform(event, module.get("platform", "both")):
            continue
        event_name = event["name"]
        payload_def = event.get("payload")
        if payload_def is None:
            payload_def = {"type": "object"}
        # Check if payload is a complex object - use payload model
        if payload_def.get("type") == "object" and "properties" in payload_def and payload_def["properties"]:
            payload_model_name = get_payload_model_name(event_name)
            payload_type = payload_model_name
        else:
            payload_type = map_type(payload_def, True, module_types)
        # Capitalize first letter only (remove "on" prefix)
        event_method_name = event_name[2:]
        event_method_name = event_method_name[0].upper() + event_method_name[1:]
        code_lines.append(f"    virtual FireboltSubscription On{event_method_name}(std::function<void(const {payload_type}&, bool cancelled)> listener) = 0;")
        code_lines.append("")
    
    code_lines.append("};")
    return "\n".join(code_lines)


def generate_implementation(module: Dict[str, Any], module_lower: str, module_types: List[Dict[str, Any]]) -> str:
    """Generate implementation class code."""
    module_name = module["module"]
    code_lines = [f"class {module_name} : public I{module_name} {{"]
    code_lines.append("public:")
    code_lines.append(f"    explicit {module_name}(core::FireboltClient& client)")
    code_lines.append(f"        : m_client(client)")
    code_lines.append("    {")
    code_lines.append("    }")
    code_lines.append("")
    
    # Generate methods for properties
    for prop in module.get("properties", []):
        if not filter_api_by_platform(prop, module.get("platform", "both")):
            continue
        prop_name = prop["name"]
        result_def = prop.get("result")
        if result_def is None:
            result_def = {"type": "string"}
        # Check if result is a complex object - use result model
        if result_def.get("type") == "object" and "properties" in result_def and result_def["properties"]:
            result_model_name = get_result_model_name(prop_name)
            result_type = result_model_name
        else:
            result_type = map_result_type(result_def, module_types)
        jsonrpc_method = f"{module_lower}.{prop_name}"
        code_lines.append(f"    FireboltOperation<{result_type}> Get{prop_name.capitalize()}() override")
        code_lines.append("    {")
        code_lines.append(f"        return m_client.Send<{result_type}>(\"{jsonrpc_method}\", FireboltObject{{}});")
        code_lines.append("    }")
        code_lines.append("")
    
    # Generate methods for actions
    for action in module.get("actions", []):
        if not filter_api_by_platform(action, module.get("platform", "both")):
            continue
        action_name = action["name"]
        result_def = action.get("result")
        if result_def is None:
            result_def = {"type": "void"}
        # Check if result is a complex object - use result model
        if result_def.get("type") == "object" and "properties" in result_def and result_def["properties"]:
            result_model_name = get_result_model_name(action_name)
            result_type = result_model_name
        else:
            result_type = map_result_type(result_def, module_types)
        params = action.get("params", [])
        request_model_name = get_request_model_name(action_name)
        param_str = generate_params(params, module_types, request_model_name)
        jsonrpc_method = f"{module_lower}.{action_name}"
        code_lines.append(f"    FireboltOperation<{result_type}> {action_name.capitalize()}({param_str}) override")
        code_lines.append("    {")
        if len(params) > 1 and request_model_name:
            # Multiple parameters - use request object directly
            code_lines.append(f"        FireboltObject request;")
            code_lines.append(f"        params.write(request);")
            code_lines.append(f"        return m_client.Send<{result_type}>(\"{jsonrpc_method}\", request);")
        elif params:
            # Single parameter - check if it's an object type
            param = params[0]
            param_name = param["name"]
            param_type_def = get_param_type_def(param)
            primitive = param_type_def.get("type", "string")
            required = param.get("required", True)
            
            # Check if this is an object type (has properties)
            has_properties = "properties" in param and param["properties"]
            if not has_properties and "properties" in param_type_def:
                has_properties = param_type_def["properties"]
            
            if has_properties:
                # Single object parameter - use request object pattern
                code_lines.append(f"        FireboltObject request;")
                code_lines.append(f"        {param_name}.write(request);")
                code_lines.append(f"        return m_client.Send<{result_type}>(\"{jsonrpc_method}\", request);")
            else:
                # Single primitive, array, or enum parameter
                code_lines.append(f"        FireboltObject request;")
                
                # Check if this is an enum type
                is_enum = False
                if "$ref" in param_type_def:
                    ref = param_type_def["$ref"]
                    if ref.startswith("#/types/"):
                        type_name = ref.replace("#/types/", "")
                        for type_info in module_types:
                            if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                                is_enum = True
                                enum_name = type_name
                                break
                elif "kind" in param_type_def and param_type_def["kind"] == "enum":
                    is_enum = True
                    enum_name = param_name
                
                if primitive == "array":
                    # Array parameter - use vector
                    item_type_def = param_type_def.get("items", {"type": "string"})
                    item_type = map_type(item_type_def, True, module_types)
                    code_lines.append(f"        request.set<std::vector<{item_type}>>(\"{param_name}\", {param_name});")
                elif is_enum:
                    # Convert enum to string using enum helper
                    if required:
                        code_lines.append(f"        request.set<std::string>(\"{param_name}\", {enum_name}ToString({param_name}));")
                    else:
                        code_lines.append(f"        if ({param_name}.has_value()) {{")
                        code_lines.append(f"            request.set<std::string>(\"{param_name}\", {enum_name}ToString({param_name}.value()));")
                        code_lines.append(f"        }}")
                elif primitive == "bool" or primitive == "boolean":
                    if required:
                        code_lines.append(f"        request.set<bool>(\"{param_name}\", {param_name});")
                    else:
                        code_lines.append(f"        if ({param_name}.has_value()) {{")
                        code_lines.append(f"            request.set<bool>(\"{param_name}\", {param_name}.value());")
                        code_lines.append(f"        }}")
                elif primitive == "unsigned":
                    if required:
                        code_lines.append(f"        request.set<uint64_t>(\"{param_name}\", {param_name});")
                    else:
                        code_lines.append(f"        if ({param_name}.has_value()) {{")
                        code_lines.append(f"            request.set<uint64_t>(\"{param_name}\", {param_name}.value());")
                        code_lines.append(f"        }}")
                elif primitive == "integer":
                    if required:
                        code_lines.append(f"        request.set<int64_t>(\"{param_name}\", {param_name});")
                    else:
                        code_lines.append(f"        if ({param_name}.has_value()) {{")
                        code_lines.append(f"            request.set<int64_t>(\"{param_name}\", {param_name}.value());")
                        code_lines.append(f"        }}")
                elif primitive == "double" or primitive == "number":
                    if required:
                        code_lines.append(f"        request.set<double>(\"{param_name}\", {param_name});")
                    else:
                        code_lines.append(f"        if ({param_name}.has_value()) {{")
                        code_lines.append(f"            request.set<double>(\"{param_name}\", {param_name}.value());")
                        code_lines.append(f"        }}")
                else:
                    if required:
                        code_lines.append(f"        request.set<std::string>(\"{param_name}\", {param_name});")
                    else:
                        code_lines.append(f"        if ({param_name}.has_value()) {{")
                        code_lines.append(f"            request.set<std::string>(\"{param_name}\", {param_name}.value());")
                        code_lines.append(f"        }}")
                code_lines.append(f"        return m_client.Send<{result_type}>(\"{jsonrpc_method}\", request);")
        else:
            # No parameters - use empty object
            code_lines.append(f"        return m_client.Send<{result_type}>(\"{jsonrpc_method}\", FireboltObject{{}});")
        code_lines.append("    }")
        code_lines.append("")
    
    # Generate methods for events
    for event in module.get("events", []):
        if not filter_api_by_platform(event, module.get("platform", "both")):
            continue
        event_name = event["name"]
        payload_def = event.get("payload")
        if payload_def is None:
            payload_def = {"type": "object"}
        # Check if payload is a complex object - use payload model
        if payload_def.get("type") == "object" and "properties" in payload_def and payload_def["properties"]:
            payload_model_name = get_payload_model_name(event_name)
            payload_type = payload_model_name
        else:
            payload_type = map_type(payload_def, True, module_types)
        jsonrpc_method = f"{module_lower}.{event_name}"
        # Capitalize first letter only (remove "on" prefix)
        event_method_name = event_name[2:]
        event_method_name = event_method_name[0].upper() + event_method_name[1:]
        code_lines.append(f"    FireboltSubscription On{event_method_name}(std::function<void(const {payload_type}&, bool cancelled)> listener) override")
        code_lines.append("    {")
        
        # Check if payload is an enum type - if so, use string subscription with adapter
        if is_enum_type(payload_def, module_types):
            # Extract the type name for the FromString helper
            ref = None
            if "$ref" in payload_def:
                ref = payload_def["$ref"]
            elif "type" in payload_def and isinstance(payload_def["type"], dict) and "$ref" in payload_def["type"]:
                ref = payload_def["type"]["$ref"]
            
            if ref and ref.startswith("#/types/"):
                type_name = ref.replace("#/types/", "")
                cpp_type = sanitize_identifier(type_name)
                code_lines.append(f"        return m_client.Subscribe<std::string>(\"{jsonrpc_method}\", [listener](const std::string& value, bool cancelled) {{")
                code_lines.append(f"            listener({cpp_type}FromString(value), cancelled);")
                code_lines.append("        });")
            elif ref and ref.startswith("shared:"):
                type_name = ref.replace("shared:", "")
                cpp_type = sanitize_identifier(type_name)
                code_lines.append(f"        return m_client.Subscribe<std::string>(\"{jsonrpc_method}\", [listener](const std::string& value, bool cancelled) {{")
                code_lines.append(f"            listener(shared::{cpp_type}FromString(value), cancelled);")
                code_lines.append("        });")
            else:
                # Fallback to direct subscription if we can't determine the type
                code_lines.append(f"        return m_client.Subscribe<{payload_type}>(\"{jsonrpc_method}\", [listener](const {payload_type}& value, bool cancelled) {{")
                code_lines.append(f"            listener(value, cancelled);")
                code_lines.append("        });")
        elif is_enum_array_type(payload_def, module_types):
            # Extract the type name for the string array to enum array conversion helper
            items_def = payload_def.get("items", {})
            # Handle both string and object formats for items
            if isinstance(items_def, str):
                items_def = {"type": items_def}
            ref = items_def.get("$ref", "")
            if ref and ref.startswith("#/types/"):
                type_name = ref.replace("#/types/", "")
                cpp_type = sanitize_identifier(type_name)
                code_lines.append(f"        return m_client.Subscribe<std::vector<std::string>>(\"{jsonrpc_method}\", [listener](const std::vector<std::string>& value, bool cancelled) {{")
                code_lines.append(f"            listener({cpp_type}VectorFromStringArray(value), cancelled);")
                code_lines.append("        });")
            else:
                # Fallback to direct subscription if we can't determine the type
                code_lines.append(f"        return m_client.Subscribe<{payload_type}>(\"{jsonrpc_method}\", [listener](const {payload_type}& value, bool cancelled) {{")
                code_lines.append(f"            listener(value, cancelled);")
                code_lines.append("        });")
        else:
            code_lines.append(f"        return m_client.Subscribe<{payload_type}>(\"{jsonrpc_method}\", [listener](const {payload_type}& value, bool cancelled) {{")
            code_lines.append(f"            listener(value, cancelled);")
            code_lines.append("        });")
        
        code_lines.append("    }")
        code_lines.append("")
    
    code_lines.append("private:")
    code_lines.append("    core::FireboltClient& m_client;")
    code_lines.append("};")
    
    return "\n".join(code_lines)


def generate_test(module: Dict[str, Any], test_dir: Path, is_extension: bool = False) -> None:
    """Generate integration test for a module."""
    module_name = module["module"]
    module_lower = module_name.lower()
    module_types = module.get("types", [])
    
    client_qualifier = "core::" if is_extension else ""
    
    # Generate event injection tests for all modules
    events = module.get("events", [])
    event_tests = ""
    
    if events:
        for event in events:
            if not filter_api_by_platform(event, module.get("platform", "both")):
                continue
            event_name = event["name"]
            jsonrpc_method = f"{module_lower}.{event_name}"
            # Capitalize first letter only (remove "on" prefix)
            event_method_name = event_name[2:]
            event_method_name = event_method_name[0].upper() + event_method_name[1:]
            payload_def = event.get("payload")
            if payload_def is None:
                payload_def = {"type": "object"}
            # Check if payload is a complex object - use payload model
            if payload_def.get("type") == "object" and "properties" in payload_def and payload_def["properties"]:
                payload_model_name = get_payload_model_name(event_name)
                payload_type = payload_model_name
            else:
                payload_type = map_type(payload_def, True, module_types)
            
            # Get first example for notification injection
            examples = event.get("examples", [])
            first_example = examples[0] if examples else {}
            # Check for params first (notification format), then payload
            example_data = first_example.get("params", first_example.get("payload", {}))
            
            # Generate notification JSON from example data
            # Check if payload is an enum type
            is_enum = is_enum_type(payload_def, module_types)
            
            # Handle primitive payloads with "value" key pattern
            if isinstance(example_data, dict) and "value" in example_data and len(example_data) == 1:
                # Extract the actual value for primitive payloads
                example_data = example_data["value"]
            
            # Build the params field JSON
            if is_enum:
                # Enum payload - use the example string value
                if isinstance(example_data, str):
                    params_field = f'"{example_data}"'
                else:
                    params_field = '"hdcp1.4"'  # Default fallback
            elif payload_type == "std::string":
                # String payload - just use the value directly
                if isinstance(example_data, str):
                    params_field = f'"{example_data}"'
                else:
                    params_field = '"test"'
            elif payload_type == "FireboltObject":
                # Object payload - use empty object for now
                params_field = "{}"
            elif isinstance(example_data, list):
                # Array payload - serialize the example array
                import json
                params_field = json.dumps(example_data)
            elif isinstance(example_data, (int, float, bool)):
                # Primitive numeric/boolean values - use directly
                if isinstance(example_data, bool):
                    params_field = "true" if example_data else "false"
                else:
                    params_field = str(example_data)
            elif isinstance(example_data, dict):
                # Structured payload - serialize the example data
                import json
                params_field = json.dumps(example_data)
            else:
                # Structured payload - use empty object for now
                params_field = "{}"
            
            # Generate event injection test
            # Use notification format: method + params, no id
            event_tests += f"""
TEST({module_name}Integration, EventInjection_{event_method_name})
{{
    auto transport = std::make_shared<transport::ExampleTransport>();
    {client_qualifier}FireboltClient client(transport);

    {module_name} {module_lower}(client);

    // Subscribe to event
    bool event_received = false;
    {payload_type} received_payload;
    auto subscription = {module_lower}.On{event_method_name}([&event_received, &received_payload](const {payload_type}& payload, bool cancelled) {{
        event_received = true;
        received_payload = payload;
    }});

    ASSERT_TRUE(subscription.IsActive());

    // Reset flag before injecting event
    event_received = false;

    // Inject event notification as JSON-RPC (no id, just method + params)
    std::string event_json = R"({{"method": "{jsonrpc_method}", "params": {params_field}}})";
    transport->InjectMessage(event_json);

    // Wait for event to be processed
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    ASSERT_TRUE(event_received);"""

            # Add payload field assertions for structured payloads
            # For primitive payloads, just assert the value directly
            if payload_type in ["std::string", "uint64_t", "bool", "int", "float", "double"]:
                # Primitive payload - assert the value directly
                if isinstance(example_data, str):
                    event_tests += f'\n    ASSERT_EQ(received_payload, "{example_data}");'
                elif isinstance(example_data, bool):
                    event_tests += f'\n    ASSERT_EQ(received_payload, {str(example_data).lower()});'
                elif isinstance(example_data, (int, float)):
                    event_tests += f'\n    ASSERT_EQ(received_payload, {example_data});'
                else:
                    event_tests += f'\n    // TODO: Add assertion for {payload_type}'
            elif isinstance(example_data, dict) and example_data:
                # Check if payload is a struct with properties
                # Handle both type: object and kind: object
                has_properties = payload_def.get("type") == "object" and "properties" in payload_def
                if not has_properties:
                    # Check if it's a type reference to an object
                    # Handle both direct $ref and nested under type
                    ref = None
                    if "$ref" in payload_def:
                        ref = payload_def["$ref"]
                    elif "type" in payload_def and isinstance(payload_def["type"], dict) and "$ref" in payload_def["type"]:
                        ref = payload_def["type"]["$ref"]
                    
                    if ref and ref.startswith("#/types/"):
                        type_name = ref.replace("#/types/", "")
                        for type_info in module_types:
                            if type_info.get("name") == type_name:
                                if type_info.get("kind") == "object" and "properties" in type_info:
                                    has_properties = True
                                    payload_def = type_info  # Use the type definition
                                    break
                
                if has_properties:
                    # Get property definitions
                    props = payload_def["properties"]
                    prop_map = {p["name"]: p for p in props}
                    
                    for key, value in example_data.items():
                        prop_def = prop_map.get(key, {})
                        # Check if this property is an enum type
                        # Handle both direct $ref and nested in type dict
                        is_enum_field = False
                        enum_name = None
                        
                        # Check for direct $ref
                        if "$ref" in prop_def:
                            ref = prop_def["$ref"]
                            if ref.startswith("#/types/"):
                                type_name = ref.replace("#/types/", "")
                                for type_info in module_types:
                                    if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                                        is_enum_field = True
                                        enum_name = type_name
                                        break
                        # Check for nested $ref in type dict
                        elif "type" in prop_def and isinstance(prop_def["type"], dict) and "$ref" in prop_def["type"]:
                            ref = prop_def["type"]["$ref"]
                            if ref.startswith("#/types/"):
                                type_name = ref.replace("#/types/", "")
                                for type_info in module_types:
                                    if type_info.get("name") == type_name and type_info.get("kind") == "enum":
                                        is_enum_field = True
                                        enum_name = type_name
                                        break
                        
                        if is_enum_field and enum_name:
                            # For enum fields, use the enum value
                            safe_enum_name = sanitize_identifier(value)
                            event_tests += f'\n    ASSERT_EQ(received_payload.{key}, {module_lower}::{enum_name}::{safe_enum_name});'
                        elif isinstance(value, str):
                            event_tests += f'\n    ASSERT_EQ(received_payload.{key}, "{value}");'
                        elif isinstance(value, bool):
                            event_tests += f'\n    ASSERT_EQ(received_payload.{key}, {str(value).lower()});'
                        elif isinstance(value, (int, float)):
                            event_tests += f'\n    ASSERT_EQ(received_payload.{key}, {value});'
                        else:
                            # Array or other types - skip assertion for complex types
                            event_tests += f'\n    // TODO: Add assertion for {key}'
                else:
                    # Fallback for non-struct payloads - skip assertions for complex types
                    for key, value in example_data.items():
                        if isinstance(value, str):
                            event_tests += f'\n    ASSERT_EQ(received_payload.{key}, "{value}");'
                        elif isinstance(value, bool):
                            event_tests += f'\n    ASSERT_EQ(received_payload.{key}, {str(value).lower()});'
                        elif isinstance(value, (int, float)):
                            event_tests += f'\n    ASSERT_EQ(received_payload.{key}, {value});'
                        else:
                            # Array or other types - skip assertion
                            event_tests += f'\n    // TODO: Add assertion for {key}'
            elif is_enum and isinstance(example_data, str):
                # Payload is directly an enum type
                enum_name = None
                if "$ref" in payload_def:
                    ref = payload_def["$ref"]
                    if ref.startswith("#/types/"):
                        enum_name = ref.replace("#/types/", "")
                if enum_name:
                    safe_enum_name = sanitize_identifier(example_data)
                    event_tests += f'\n    ASSERT_EQ(received_payload, {module_lower}::{enum_name}::{safe_enum_name});'
                else:
                    # Fallback to string comparison if we can't determine the enum type
                    event_tests += f'\n    // TODO: Add enum assertion for payload'

            event_tests += "\n}\n\n"
    
    test_content = f"""/*
 * Integration test for {"extension" if is_extension else "core"} path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/{"extension/" + module_name + "/" + module_lower + ".h" if is_extension else "core/" + module_name + ".h"}"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {{
namespace {"extension" if is_extension else "core"} {{
namespace {module_lower} {{
namespace test {{

TEST({module_name}Integration, Instantiation)
{{
    auto transport = std::make_shared<transport::ExampleTransport>();
    {client_qualifier}FireboltClient client(transport);

    {module_name} {module_lower}(client);

    ASSERT_TRUE(true);
}}
{event_tests}}} // namespace test
}} // namespace {module_lower}
}} // namespace {"extension" if is_extension else "core"}
}} // namespace firebolt
"""
    
    # Write test file
    test_prefix = "test_extension_" if is_extension else "test_core_"
    test_path = test_dir / f"{test_prefix}{module_lower}.cpp"
    with open(test_path, 'w') as f:
        f.write(test_content)
    
    print(f"Generated test: {test_path}")


def main():
    parser = argparse.ArgumentParser(
        description="Generate C++ headers from OpenSpec YAML specifications"
    )
    parser.add_argument(
        "--spec-dir",
        required=False,
        help="Directory containing OpenSpec spec files (default: openspec/specs/api/core or openspec/specs/api/extension with --extension)"
    )
    parser.add_argument(
        "--output-dir",
        required=False,
        help="Output directory for generated headers (default: include/firebolt/core or include/firebolt/extension with --extension)"
    )
    parser.add_argument(
        "--test-dir",
        required=False,
        help="Output directory for generated tests (default: tests/integration)"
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
        output_dir_default = "include/firebolt/extension"
    else:
        spec_dir_default = "openspec/specs/api/core"
        output_dir_default = "include/firebolt/core"
    
    spec_dir = Path(args.spec_dir) if args.spec_dir else Path(spec_dir_default)
    output_dir = Path(args.output_dir) if args.output_dir else Path(output_dir_default)
    test_dir = Path(args.test_dir) if args.test_dir else Path("tests/integration")
    is_extension = args.extension
    
    # Ensure output directories exist
    output_dir.mkdir(parents=True, exist_ok=True)
    test_dir.mkdir(parents=True, exist_ok=True)
    
    # Discover all spec files
    # Look for both spec.md in current dir and */spec.md in subdirectories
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
        
        # Generate header
        generate_header(module, output_dir, is_extension)
        
        # Generate test
        generate_test(module, test_dir, is_extension)
    
    print(f"\nGeneration complete!")
    print(f"Headers generated to: {output_dir}")
    print(f"Tests generated to: {test_dir}")


if __name__ == "__main__":
    main()
