#!/usr/bin/env python3
"""
OpenSpec Utilities

Shared utilities for OpenSpec-based code generation.
Used by both C++ and C API header generators.
"""

import os
import yaml
from pathlib import Path
from typing import Dict, List, Any, Optional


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


def get_nested_object_name(parent_name: str, field_name: str) -> str:
    """Generate a nested object struct name from parent and field names."""
    parent_sanitized = sanitize_identifier(parent_name)
    field_sanitized = sanitize_identifier(field_name)
    return f"{parent_sanitized}{field_sanitized}"


def get_request_model_name(action_name: str) -> str:
    """Generate request model name from action name."""
    return sanitize_identifier(action_name) + "Request"


def get_result_model_name(action_name: str) -> str:
    """Generate result model name from action name."""
    return sanitize_identifier(action_name) + "Result"


def get_payload_model_name(event_name: str) -> str:
    """Generate payload model name from event name."""
    return sanitize_identifier(strip_event_prefix(event_name)) + "Payload"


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


def is_enum_numeric(enum_name: str, module_types: List[Dict[str, Any]]) -> bool:
    """Check if an enum has numeric IDs (int/float types, not string types with numeric content)."""
    for type_info in module_types:
        if type_info.get("name") == enum_name and type_info.get("kind") == "enum":
            values = type_info.get("values", [])
            # Only return true if ALL values are actual numeric types (int or float)
            # String types that happen to contain numbers (like "0", "1") should be treated as strings
            return all(isinstance(value["id"], (int, float)) for value in values)
    return False
