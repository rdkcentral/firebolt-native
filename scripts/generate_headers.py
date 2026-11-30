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
    "string": "std::string",
    "unsigned": "uint64_t",
    "double": "double",
}


def sanitize_identifier(wire_value: str) -> str:
    """
    Convert wire value to safe C++ identifier.
    Example: "app:adult" -> AppAdult, "hdcp2.2" -> Hdcp2_2
    """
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


def map_type(type_def: Dict[str, Any], required: bool = True) -> str:
    """Map spec type definition to C++ type."""
    if type_def is None:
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
            cpp_type = sanitize_identifier(type_name)
        # Handle shared references
        elif ref.startswith("shared:"):
            cpp_type = sanitize_identifier(ref.replace("shared:", ""))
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
            items_def = type_def.get("items", {"type": "string"})
            item_type = map_type(items_def, True)
            cpp_type = f"std::vector<{item_type}>"
            # Wrap in std::optional if not required
            if not required:
                return f"std::optional<{cpp_type}>"
            return cpp_type
    
    cpp_type = "std::string"  # Default fallback
    # Wrap in std::optional if not required
    if not required:
        return f"std::optional<{cpp_type}>"
    return cpp_type


def generate_params(params: List[Dict[str, Any]]) -> str:
    """Generate parameter list for method signature."""
    if not params:
        return ""
    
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
        param_type = map_type(param_type_def, required)
        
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


def filter_by_platform(module: Dict[str, Any]) -> bool:
    """Filter module by platform - return True if should process."""
    platform = module.get("platform", "both")
    return platform in ["native", "both"]


def filter_api_by_platform(api: Dict[str, Any], module_platform: str) -> bool:
    """Filter API by platform - return True if should process."""
    api_platform = api.get("platform", module_platform)
    return api_platform in ["native", "both"]


def generate_header(module: Dict[str, Any], output_dir: Path) -> None:
    """Generate C++ header for a module."""
    module_name = module["module"]
    module_lower = module_name.lower()
    
    # Setup Jinja2 environment
    env = Environment(loader=FileSystemLoader(os.path.dirname(os.path.abspath(__file__))))
    
    # Generate model types
    types_code = generate_model_types(module)
    
    # Generate request models for actions with parameters
    request_models_code = ""
    module_types = module.get("types", [])
    for action in module.get("actions", []):
        if not filter_api_by_platform(action, module.get("platform", "both")):
            continue
        action_name = action["name"]
        params = action.get("params", [])
        if params:
            request_model = generate_request_model(action_name, params, module_types)
            request_models_code += request_model
    
    # Combine types and request models
    if request_models_code:
        types_code = types_code + "\n" + request_models_code
    
    # Generate interface and implementation
    interface_code = generate_interface(module, module_lower)
    implementation_code = generate_implementation(module, module_lower)
    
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

namespace firebolt {{
namespace core {{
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
}} // namespace core
}} // namespace firebolt
"""
    
    # Write header file
    output_path = output_dir / f"{module_name}.h"
    with open(output_path, 'w') as f:
        f.write(header_content)
    
    print(f"Generated header: {output_path}")


def generate_model_types(module: Dict[str, Any]) -> str:
    """Generate model type code (enums and structs)."""
    types = module.get("types", [])
    module_name = module.get("module", "")
    code_lines = []
    
    # Skip internal types for shared module
    skipped_types = {"ListenResponse", "FireboltError"}
    
    # Track enums for helper generation
    enum_types = {}
    
    for type_def in types:
        name = type_def["name"]
        
        # Skip internal types for shared module
        if module_name == "Shared" and name in skipped_types:
            continue
        
        kind = type_def.get("kind", "object")
        
        if kind == "enum":
            code_lines.append(f"enum class {name} {{")
            for value in type_def.get("values", []):
                wire_id = value["id"]
                safe_id = sanitize_identifier(wire_id)
                code_lines.append(f"    {safe_id},  // {value['description']}")
            code_lines.append("};")
            code_lines.append("")
            # Track enum for helper generation
            enum_types[name] = type_def.get("values", [])
        elif kind == "object":
            code_lines.append(f"struct {name} : public FireboltModel<{name}> {{")
            for prop in type_def.get("properties", []):
                prop_name = prop["name"]
                prop_type = map_type(prop)
                constraint = format_constraint(prop)
                constraint_comment = f"  // Constraints: {{constraint}}" if constraint else ""
                code_lines.append(f"    {prop_type} {prop_name};{constraint_comment}")
            code_lines.append("")
            code_lines.append("    void write(FireboltObject& object) const override;")
            code_lines.append("    void read(const FireboltObject& object) override;")
            code_lines.append("};")
            code_lines.append("")
    
    # Generate enum helpers
    for enum_name, values in enum_types.items():
        code_lines.append(generate_enum_helper(enum_name, values))
    
    # Generate write/read method implementations for object types
    for type_def in types:
        name = type_def["name"]
        
        # Skip internal types for shared module
        if module_name == "Shared" and name in skipped_types:
            continue
        
        kind = type_def.get("kind", "object")
        
        if kind == "object":
            write_body = generate_write_method(type_def)
            code_lines.append(f"void {name}::write(FireboltObject& object) const {{")
            code_lines.append(write_body)
            code_lines.append("}")
            code_lines.append("")
            read_body = generate_read_method(type_def)
            code_lines.append(f"void {name}::read(const FireboltObject& object) {{")
            code_lines.append(read_body)
            code_lines.append("}")
            code_lines.append("")
    
    return "\n".join(code_lines)


def generate_enum_helper(enum_name: str, values: List[Dict[str, Any]]) -> str:
    """Generate enum toString/fromString helper functions."""
    code_lines = []
    
    # Generate toString helper
    code_lines.append(f"static std::string {enum_name}ToString({enum_name} value) {{")
    code_lines.append("    switch (value) {")
    for value in values:
        wire_id = value["id"]
        safe_id = sanitize_identifier(wire_id)
        code_lines.append(f"        case {enum_name}::{safe_id}: return \"{wire_id}\";")
    code_lines.append("    }")
    code_lines.append(f"    return \"{values[0]['id']}\";  // default")
    code_lines.append("}")
    code_lines.append("")
    
    # Generate fromString helper
    code_lines.append(f"static {enum_name} {enum_name}FromString(const std::string& str) {{")
    for value in values:
        wire_id = value["id"]
        safe_id = sanitize_identifier(wire_id)
        code_lines.append(f"    if (str == \"{wire_id}\") return {enum_name}::{safe_id};")
    safe_default = sanitize_identifier(values[0]["id"])
    code_lines.append(f"    return {enum_name}::{safe_default};  // default")
    code_lines.append("}")
    code_lines.append("")
    
    return "\n".join(code_lines)


def generate_write_method(type_def: Dict[str, Any]) -> str:
    """Generate write() method implementation body for a model type."""
    code_lines = []
    
    for prop in type_def.get("properties", []):
        prop_name = prop["name"]
        prop_type_def = prop
        required = prop.get("required", True)
        
        # Handle optional fields
        if not required:
            code_lines.append(f"    if ({prop_name}.has_value()) {{")
            indent = "        "
        else:
            indent = "    "
        
        # Generate the set call based on type
        ref = None
        if "$ref" in prop_type_def:
            ref = prop_type_def["$ref"]
        elif "type" in prop_type_def and isinstance(prop_type_def["type"], dict) and "$ref" in prop_type_def["type"]:
            ref = prop_type_def["type"]["$ref"]
        
        if ref:
            # Reference type (enum or object)
            if ref.startswith("#/types/"):
                type_name = ref.replace("#/types/", "")
                cpp_type = sanitize_identifier(type_name)
                code_lines.append(f"{indent}object.set<std::string>(\"{prop_name}\", {cpp_type}ToString({prop_name}));")
            elif ref.startswith("shared:"):
                cpp_type = sanitize_identifier(ref.replace("shared:", ""))
                code_lines.append(f"{indent}object.set<std::string>(\"{prop_name}\", {cpp_type}ToString({prop_name}));")
        else:
            # Primitive type
            primitive = prop_type_def.get("type", "string")
            if primitive == "bool":
                code_lines.append(f"{indent}object.set<bool>(\"{prop_name}\", {prop_name});")
            elif primitive == "string":
                code_lines.append(f"{indent}object.set<std::string>(\"{prop_name}\", {prop_name});")
            elif primitive == "unsigned":
                code_lines.append(f"{indent}object.set<uint64_t>(\"{prop_name}\", {prop_name});")
            elif primitive == "double":
                code_lines.append(f"{indent}object.set<double>(\"{prop_name}\", {prop_name});")
            elif primitive == "array":
                # Array type
                item_type = map_type(prop_type_def.get('items', {'type': 'string'}), True)
                code_lines.append(f"{indent}object.set<std::vector<{item_type}>>(\"{prop_name}\", {prop_name});")
            else:
                code_lines.append(f"{indent}object.set<std::string>(\"{prop_name}\", {prop_name});")
        
        if not required:
            code_lines.append("    }")
    
    return "\n".join(code_lines)


def generate_read_method(type_def: Dict[str, Any]) -> str:
    """Generate read() method implementation body for a model type."""
    code_lines = []
    
    for prop in type_def.get("properties", []):
        prop_name = prop["name"]
        prop_type_def = prop
        required = prop.get("required", True)
        
        # Check if field exists before reading
        code_lines.append(f"    if (object.has(\"{prop_name}\")) {{")
        
        # Generate the get call based on type
        ref = None
        if "$ref" in prop_type_def:
            ref = prop_type_def["$ref"]
        elif "type" in prop_type_def and isinstance(prop_type_def["type"], dict) and "$ref" in prop_type_def["type"]:
            ref = prop_type_def["type"]["$ref"]
        
        if ref:
            # Reference type (enum or object)
            if ref.startswith("#/types/"):
                type_name = ref.replace("#/types/", "")
                cpp_type = sanitize_identifier(type_name)
                code_lines.append(f"        {prop_name} = {cpp_type}FromString(object.get<std::string>(\"{prop_name}\"));")
            elif ref.startswith("shared:"):
                cpp_type = sanitize_identifier(ref.replace("shared:", ""))
                code_lines.append(f"        {prop_name} = {cpp_type}FromString(object.get<std::string>(\"{prop_name}\"));")
        else:
            # Primitive type
            primitive = prop_type_def.get("type", "string")
            if primitive == "bool":
                code_lines.append(f"        {prop_name} = object.get<bool>(\"{prop_name}\");")
            elif primitive == "string":
                code_lines.append(f"        {prop_name} = object.get<std::string>(\"{prop_name}\");")
            elif primitive == "unsigned":
                code_lines.append(f"        {prop_name} = object.get<uint64_t>(\"{prop_name}\");")
            elif primitive == "double":
                code_lines.append(f"        {prop_name} = object.get<double>(\"{prop_name}\");")
            elif primitive == "array":
                # Array type
                item_type = map_type(prop_type_def.get("items", {"type": "string"}), True)
                code_lines.append(f"        {prop_name} = object.get<std::vector<{item_type}>>(\"{prop_name}\");")
            else:
                code_lines.append(f"        {prop_name} = object.get<std::string>(\"{prop_name}\");")
        
        code_lines.append("    }")
    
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


def generate_request_model(action_name: str, params: List[Dict[str, Any]], module_types: List[Dict[str, Any]]) -> str:
    """Generate request model struct for method parameters."""
    code_lines = []
    
    param_count = len(params)
    
    if param_count == 0:
        # No request model needed
        return ""
    
    request_model_name = get_request_model_name(action_name)
    code_lines.append(f"struct {request_model_name} : public FireboltModel<{request_model_name}> {{")
    
    # Add fields based on parameter pattern
    if param_count == 1 and is_primitive_type(params[0]):
        # Single primitive - use "value" field
        param = params[0]
        param_type = map_type(param, param.get("required", True))
        code_lines.append(f"    {param_type} value;")
    else:
        # Multiple params or complex param - use named fields
        for param in params:
            param_name = param["name"]
            param_type = map_type(param, param.get("required", True))
            code_lines.append(f"    {param_type} {param_name};")
    
    code_lines.append("")
    code_lines.append("    void write(FireboltObject& object) const override;")
    code_lines.append("    void read(const FireboltObject& object) override;")
    code_lines.append("};")
    code_lines.append("")
    
    # Generate write method
    code_lines.append(f"void {request_model_name}::write(FireboltObject& object) const {{")
    if param_count == 1 and is_primitive_type(params[0]):
        # Single primitive - write to "value" key
        param = params[0]
        primitive = param.get("type", "string")
        if primitive == "bool":
            code_lines.append("    object.set<bool>(\"value\", value);")
        elif primitive == "string":
            code_lines.append("    object.set<std::string>(\"value\", value);")
        elif primitive == "unsigned":
            code_lines.append("    object.set<uint64_t>(\"value\", value);")
        elif primitive == "double":
            code_lines.append("    object.set<double>(\"value\", value);")
        else:
            code_lines.append("    object.set<std::string>(\"value\", value);")
    else:
        # Multiple params or complex param - write to named keys
        for param in params:
            param_name = param["name"]
            param_type_def = param
            required = param.get("required", True)
            
            if not required:
                code_lines.append(f"    if ({param_name}.has_value()) {{")
                indent = "        "
            else:
                indent = "    "
            
            if "$ref" in param_type_def:
                # Enum or object reference
                ref = param_type_def["$ref"]
                if ref.startswith("#/types/"):
                    type_name = ref.replace("#/types/", "")
                    cpp_type = sanitize_identifier(type_name)
                    code_lines.append(f"{indent}object.set<std::string>(\"{param_name}\", {cpp_type}ToString({param_name}));")
                elif ref.startswith("shared:"):
                    cpp_type = sanitize_identifier(ref.replace("shared:", ""))
                    code_lines.append(f"{indent}object.set<std::string>(\"{param_name}\", {cpp_type}ToString({param_name}));")
            else:
                # Primitive type
                primitive = param_type_def.get("type", "string")
                if primitive == "bool":
                    code_lines.append(f"{indent}object.set<bool>(\"{param_name}\", {param_name});")
                elif primitive == "string":
                    code_lines.append(f"{indent}object.set<std::string>(\"{param_name}\", {param_name});")
                elif primitive == "unsigned":
                    code_lines.append(f"{indent}object.set<uint64_t>(\"{param_name}\", {param_name});")
                elif primitive == "double":
                    code_lines.append(f"{indent}object.set<double>(\"{param_name}\", {param_name});")
                elif primitive == "array":
                    item_type = map_type(param_type_def.get("items", {"type": "string"}), True)
                    code_lines.append(f"{indent}object.set<std::vector<{item_type}>>(\"{param_name}\", {param_name});")
                else:
                    code_lines.append(f"{indent}object.set<std::string>(\"{param_name}\", {param_name});")
            
            if not required:
                code_lines.append("    }")
    
    code_lines.append("}")
    code_lines.append("")
    
    # Generate read method
    code_lines.append(f"void {request_model_name}::read(const FireboltObject& object) {{")
    if param_count == 1 and is_primitive_type(params[0]):
        # Single primitive - read from "value" key
        param = params[0]
        primitive = param.get("type", "string")
        if primitive == "bool":
            code_lines.append("    if (object.has(\"value\")) { value = object.get<bool>(\"value\"); }")
        elif primitive == "string":
            code_lines.append("    if (object.has(\"value\")) { value = object.get<std::string>(\"value\"); }")
        elif primitive == "unsigned":
            code_lines.append("    if (object.has(\"value\")) { value = object.get<uint64_t>(\"value\"); }")
        elif primitive == "double":
            code_lines.append("    if (object.has(\"value\")) { value = object.get<double>(\"value\"); }")
        else:
            code_lines.append("    if (object.has(\"value\")) { value = object.get<std::string>(\"value\"); }")
    else:
        # Multiple params or complex param - read from named keys
        for param in params:
            param_name = param["name"]
            param_type_def = param
            code_lines.append(f"    if (object.has(\"{param_name}\")) {{")
            
            if "$ref" in param_type_def:
                # Enum or object reference
                ref = param_type_def["$ref"]
                if ref.startswith("#/types/"):
                    type_name = ref.replace("#/types/", "")
                    cpp_type = sanitize_identifier(type_name)
                    code_lines.append(f"        {param_name} = {cpp_type}FromString(object.get<std::string>(\"{param_name}\"));")
                elif ref.startswith("shared:"):
                    cpp_type = sanitize_identifier(ref.replace("shared:", ""))
                    code_lines.append(f"        {param_name} = {cpp_type}FromString(object.get<std::string>(\"{param_name}\"));")
            else:
                # Primitive type
                primitive = param_type_def.get("type", "string")
                if primitive == "bool":
                    code_lines.append(f"        {param_name} = object.get<bool>(\"{param_name}\");")
                elif primitive == "string":
                    code_lines.append(f"        {param_name} = object.get<std::string>(\"{param_name}\");")
                elif primitive == "unsigned":
                    code_lines.append(f"        {param_name} = object.get<uint64_t>(\"{param_name}\");")
                elif primitive == "double":
                    code_lines.append(f"        {param_name} = object.get<double>(\"{param_name}\");")
                elif primitive == "array":
                    item_type = map_type(param_type_def.get("items", {"type": "string"}), True)
                    code_lines.append(f"        {param_name} = object.get<std::vector<{item_type}>>(\"{param_name}\");")
                else:
                    code_lines.append(f"        {param_name} = object.get<std::string>(\"{param_name}\");")
            
            code_lines.append("    }")
    
    code_lines.append("}")
    code_lines.append("")
    
    return "\n".join(code_lines)


def generate_interface(module: Dict[str, Any], module_lower: str) -> str:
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
        result_type = map_type(prop.get("result", {"type": "string"}))
        code_lines.append(f"    virtual FireboltOperation<{result_type}> Get{prop_name.capitalize()}() = 0;")
        code_lines.append("")
    
    # Generate methods for actions
    for action in module.get("actions", []):
        if not filter_api_by_platform(action, module.get("platform", "both")):
            continue
        action_name = action["name"]
        result_type = map_type(action.get("result", {"type": "void"}))
        params = action.get("params", [])
        param_str = generate_params(params)
        code_lines.append(f"    virtual FireboltOperation<{result_type}> {action_name.capitalize()}({param_str}) = 0;")
        code_lines.append("")
    
    # Generate methods for events
    for event in module.get("events", []):
        if not filter_api_by_platform(event, module.get("platform", "both")):
            continue
        event_name = event["name"]
        payload_type = map_type(event.get("result", {"type": "object"}))
        # Capitalize first letter only (remove "on" prefix)
        event_method_name = event_name[2:]
        event_method_name = event_method_name[0].upper() + event_method_name[1:]
        code_lines.append(f"virtual FireboltSubscription On{event_method_name}(std::function<void(const {payload_type}&)> listener) = 0;")
        code_lines.append("")
    
    code_lines.append("};")
    return "\n".join(code_lines)


def generate_implementation(module: Dict[str, Any], module_lower: str) -> str:
    """Generate implementation class code."""
    module_name = module["module"]
    code_lines = [f"class {module_name} : public I{module_name} {{"]
    code_lines.append("public:")
    code_lines.append(f"    explicit {module_name}(core::FireboltClient& client)")
    code_lines.append(f"        : m_client(client)")
    code_lines.append("    {{")
    code_lines.append("    }}")
    code_lines.append("")
    
    # Generate methods for properties
    for prop in module.get("properties", []):
        if not filter_api_by_platform(prop, module.get("platform", "both")):
            continue
        prop_name = prop["name"]
        result_type = map_type(prop.get("result", {"type": "string"}))
        jsonrpc_method = f"{module_lower}.{prop_name}"
        code_lines.append(f"    FireboltOperation<{result_type}> Get{prop_name.capitalize()}() override")
        code_lines.append("    {{")
        code_lines.append(f"        return m_client.Send<{result_type}>(\"{jsonrpc_method}\", FireboltObject{{}});")
        code_lines.append("    }}")
        code_lines.append("")
    
    # Generate methods for actions
    for action in module.get("actions", []):
        if not filter_api_by_platform(action, module.get("platform", "both")):
            continue
        action_name = action["name"]
        result_type = map_type(action.get("result", {"type": "void"}))
        params = action.get("params", [])
        param_str = generate_params(params)
        jsonrpc_method = f"{module_lower}.{action_name}"
        code_lines.append(f"    FireboltOperation<{result_type}> {action_name.capitalize()}({param_str}) override")
        code_lines.append("    {{")
        if params:
            # Use request model
            request_model_name = get_request_model_name(action_name)
            code_lines.append(f"        {request_model_name} params;")
            # Assign parameters to request model
            if len(params) == 1 and is_primitive_type(params[0]):
                # Single primitive - assign to value field
                code_lines.append("        params.value = value;")
            else:
                # Multiple params or complex - assign to named fields
                for param in params:
                    param_name = param["name"]
                    code_lines.append(f"        params.{param_name} = {param_name};")
            code_lines.append("        FireboltObject request;")
            code_lines.append("        params.write(request);")
            code_lines.append(f"        return m_client.Send<{result_type}>(\"{jsonrpc_method}\", request);")
        else:
            # No parameters - use empty object
            code_lines.append(f"        return m_client.Send<{result_type}>(\"{jsonrpc_method}\", FireboltObject{{}});")
        code_lines.append("    }}")
        code_lines.append("")
    
    # Generate methods for events
    for event in module.get("events", []):
        if not filter_api_by_platform(event, module.get("platform", "both")):
            continue
        event_name = event["name"]
        payload_type = map_type(event.get("result", {"type": "object"}))
        jsonrpc_method = f"{module_lower}.{event_name}"
        # Capitalize first letter only (remove "on" prefix)
        event_method_name = event_name[2:]
        event_method_name = event_method_name[0].upper() + event_method_name[1:]
        code_lines.append(f"    FireboltSubscription On{event_method_name}(std::function<void(const {payload_type}&)> listener) override")
        code_lines.append("    {{")
        code_lines.append(f"        return m_client.Subscribe<{payload_type}>(\"{jsonrpc_method}\", std::move(listener));")
        code_lines.append("    }}")
        code_lines.append("")
    
    code_lines.append("private:")
    code_lines.append("    core::FireboltClient& m_client;")
    code_lines.append("};")
    
    return "\n".join(code_lines)


def generate_test(module: Dict[str, Any], test_dir: Path) -> None:
    """Generate integration test for a module."""
    module_name = module["module"]
    module_lower = module_name.lower()
    
    # Generate event injection tests if module has events
    events = module.get("events", [])
    event_tests = ""
    if events:
        for event in events:
            if not filter_api_by_platform(event, module.get("platform", "both")):
                continue
            event_name = event["name"]
            # Capitalize first letter only (remove "on" prefix)
            event_method_name = event_name[2:]
            event_method_name = event_method_name[0].upper() + event_method_name[1:]
            payload_type = map_type(event.get("payload", {"type": "object"}))
            
            # Check if event has result field in examples
            examples = event.get("examples", [])
            has_result_field = False
            has_params_field = False
            for ex in examples:
                if "result" in ex:
                    has_result_field = True
                if "params" in ex:
                    has_params_field = True
            
            # Generate event injection test
            event_tests += f"""
TEST({module_name}Integration, EventInjection_{event_method_name})
{{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    {module_name} {module_lower}(client);

    // Subscribe to event
    bool event_received = false;
    auto subscription = {module_lower}.On{event_method_name}([&event_received](const {payload_type}& payload) {{
        event_received = true;
    }});

    // Inject event with result field (preferred over params)
"""
            if has_result_field:
                event_tests += f"    // Event has result field in examples - prefer result over params\n"
            elif has_params_field:
                event_tests += f"    // Event has params field in examples\n"
            
            event_tests += f"""
    ASSERT_TRUE(event_received);
}}

"""
    
    test_content = f"""/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/{module_name}.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {{
namespace core {{
namespace {module_lower} {{
namespace test {{

TEST({module_name}Integration, Instantiation)
{{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    {module_name} {module_lower}(client);

    ASSERT_TRUE(true);
}}
{event_tests}}} // namespace test
}} // namespace {module_lower}
}} // namespace core
}} // namespace firebolt
"""
    
    # Write test file
    test_path = test_dir / f"test_core_{module_lower}.cpp"
    with open(test_path, 'w') as f:
        f.write(test_content)
    
    print(f"Generated test: {test_path}")


def main():
    parser = argparse.ArgumentParser(
        description="Generate C++ headers from OpenSpec YAML specifications"
    )
    parser.add_argument(
        "--spec-dir",
        required=True,
        help="Directory containing OpenSpec spec files (openspec/specs/api/core)"
    )
    parser.add_argument(
        "--output-dir",
        required=True,
        help="Output directory for generated headers (include/firebolt/core)"
    )
    parser.add_argument(
        "--test-dir",
        required=True,
        help="Output directory for generated tests (tests/integration)"
    )
    args = parser.parse_args()
    
    spec_dir = Path(args.spec_dir)
    output_dir = Path(args.output_dir)
    test_dir = Path(args.test_dir)
    
    # Ensure output directories exist
    output_dir.mkdir(parents=True, exist_ok=True)
    test_dir.mkdir(parents=True, exist_ok=True)
    
    # Discover all spec files
    spec_files = list(spec_dir.glob("*/spec.md"))
    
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
        generate_header(module, output_dir)
        
        # Generate test
        generate_test(module, test_dir)
    
    print(f"\nGeneration complete!")
    print(f"Headers generated to: {output_dir}")
    print(f"Tests generated to: {test_dir}")


if __name__ == "__main__":
    main()
