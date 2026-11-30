#!/usr/bin/env python3
"""
Unit tests for the Firebolt API Header Generator.

Tests the key generator logic for parameter detection, request model generation,
and enum serialization helpers.
"""

import unittest
import sys
from pathlib import Path

# Add scripts directory to path
sys.path.insert(0, str(Path(__file__).parent))

from generate_headers import (
    sanitize_identifier,
    map_type,
    is_primitive_type,
    get_request_model_name,
    generate_enum_helper,
    generate_request_model,
    generate_write_method,
    generate_read_method,
)


class TestSanitizeIdentifier(unittest.TestCase):
    """Test the sanitize_identifier function."""

    def test_simple_string(self):
        """Test simple alphanumeric strings."""
        self.assertEqual(sanitize_identifier("adult"), "Adult")
        self.assertEqual(sanitize_identifier("test"), "Test")

    def test_colon_separated(self):
        """Test colon-separated identifiers."""
        self.assertEqual(sanitize_identifier("app:adult"), "App_adult")
        self.assertEqual(sanitize_identifier("shared:teen"), "Shared_teen")

    def test_dots_and_special_chars(self):
        """Test dots and special characters."""
        self.assertEqual(sanitize_identifier("hdcp2.2"), "Hdcp2_2")
        self.assertEqual(sanitize_identifier("test-value"), "Test_value")

    def test_starts_with_digit(self):
        """Test identifiers starting with a digit."""
        self.assertEqual(sanitize_identifier("0"), "_0")
        self.assertEqual(sanitize_identifier("1test"), "_1test")


class TestMapType(unittest.TestCase):
    """Test the map_type function."""

    def test_primitive_types(self):
        """Test primitive type mapping."""
        self.assertEqual(map_type({"type": "bool"}), "bool")
        self.assertEqual(map_type({"type": "string"}), "std::string")
        self.assertEqual(map_type({"type": "unsigned"}), "uint64_t")
        self.assertEqual(map_type({"type": "double"}), "double")

    def test_primitive_types_optional(self):
        """Test optional primitive types."""
        self.assertEqual(map_type({"type": "bool"}, required=False), "std::optional<bool>")
        self.assertEqual(map_type({"type": "string"}, required=False), "std::optional<std::string>")

    def test_array_type(self):
        """Test array type mapping."""
        self.assertEqual(map_type({"type": "array", "items": {"type": "string"}}), "std::vector<std::string>")
        self.assertEqual(map_type({"type": "array", "items": {"type": "unsigned"}}), "std::vector<uint64_t>")

    def test_reference_type(self):
        """Test reference type mapping."""
        self.assertEqual(map_type({"$ref": "#/types/SomeType"}), "SomeType")
        self.assertEqual(map_type({"$ref": "shared:AgePolicy"}), "shared::AgePolicy")

    def test_reference_type_optional(self):
        """Test optional reference type."""
        self.assertEqual(map_type({"$ref": "#/types/SomeType"}, required=False), "std::optional<SomeType>")

    def test_nested_reference(self):
        """Test nested reference in type dict."""
        self.assertEqual(map_type({"type": {"$ref": "#/types/SomeType"}}), "SomeType")

    def test_void_type(self):
        """Test void type for null."""
        self.assertEqual(map_type(None), "void")


class TestIsPrimitiveType(unittest.TestCase):
    """Test the is_primitive_type function."""

    def test_primitive_types(self):
        """Test primitive type detection."""
        self.assertTrue(is_primitive_type({"type": "bool"}))
        self.assertTrue(is_primitive_type({"type": "string"}))
        self.assertTrue(is_primitive_type({"type": "unsigned"}))
        self.assertTrue(is_primitive_type({"type": "double"}))

    def test_non_primitive_types(self):
        """Test non-primitive type detection."""
        self.assertFalse(is_primitive_type({"type": "array"}))
        self.assertFalse(is_primitive_type({"type": "object"}))
        self.assertFalse(is_primitive_type({"$ref": "#/types/SomeType"}))
        self.assertFalse(is_primitive_type({"type": {"$ref": "#/types/SomeType"}}))

    def test_empty_type(self):
        """Test empty type definition."""
        self.assertFalse(is_primitive_type({}))


class TestGetRequestModelName(unittest.TestCase):
    """Test the get_request_model_name function."""

    def test_lowercase_action(self):
        """Test lowercase action name."""
        self.assertEqual(get_request_model_name("watched"), "WatchedParams")

    def test_uppercase_action(self):
        """Test uppercase action name."""
        self.assertEqual(get_request_model_name("Watched"), "WatchedParams")

    def test_mixed_case_action(self):
        """Test mixed case action name."""
        self.assertEqual(get_request_model_name("startContent"), "StartContentParams")


class TestGenerateEnumHelper(unittest.TestCase):
    """Test the generate_enum_helper function."""

    def test_simple_enum(self):
        """Test simple enum with two values."""
        values = [
            {"id": "hdcp1.4", "description": "HDCP 1.4"},
            {"id": "hdcp2.2", "description": "HDCP 2.2"},
        ]
        result = generate_enum_helper("HdcpType", values)
        
        self.assertIn("static std::string HdcpTypeToString(HdcpType value)", result)
        self.assertIn('case HdcpType::Hdcp1_4: return "hdcp1.4";', result)
        self.assertIn('case HdcpType::Hdcp2_2: return "hdcp2.2";', result)
        self.assertIn('return "hdcp1.4";  // default', result)

    def test_enum_with_colon(self):
        """Test enum with colon-separated values."""
        values = [
            {"id": "app:adult", "description": "Adult content"},
            {"id": "app:child", "description": "Child content"},
        ]
        result = generate_enum_helper("AgePolicy", values)
        
        self.assertIn("static std::string AgePolicyToString(AgePolicy value)", result)
        self.assertIn('case AgePolicy::App_adult: return "app:adult";', result)
        self.assertIn('case AgePolicy::App_child: return "app:child";', result)
        self.assertIn('return "app:adult";  // default', result)

    def test_enum_from_string(self):
        """Test fromString helper generation."""
        values = [
            {"id": "0", "description": "No age policy"},
            {"id": "1", "description": "Age policy 1"},
        ]
        result = generate_enum_helper("AgePolicy", values)
        
        self.assertIn("static AgePolicy AgePolicyFromString(const std::string& str)", result)
        self.assertIn('if (str == "0") return AgePolicy::_0;', result)
        self.assertIn('if (str == "1") return AgePolicy::_1;', result)
        self.assertIn('return AgePolicy::_0;  // default', result)


class TestGenerateRequestModel(unittest.TestCase):
    """Test the generate_request_model function."""

    def test_no_params(self):
        """Test request model with no parameters."""
        result = generate_request_model("test", [], [])
        self.assertEqual(result, "")

    def test_single_primitive_param(self):
        """Test request model with single primitive parameter."""
        params = [{"name": "value", "type": "string", "required": True}]
        result = generate_request_model("test", params, [])
        
        self.assertIn("struct TestParams", result)
        self.assertIn("std::string value;", result)
        self.assertIn("void write(FireboltObject& object) const {", result)
        self.assertIn('object.set<std::string>("value", value);', result)
        self.assertIn("void read(const FireboltObject& object) {", result)

    def test_single_optional_primitive_param(self):
        """Test request model with single optional primitive parameter."""
        params = [{"name": "value", "type": "string", "required": False}]
        result = generate_request_model("test", params, [])
        
        self.assertIn("std::optional<std::string> value;", result)
        # Single primitive uses value field with .value() check in write
        self.assertIn("if (value.has_value())", result)
        self.assertIn('object.set<std::string>("value", value.value());', result)

    def test_single_complex_param(self):
        """Test request model with single complex parameter (non-primitive)."""
        # Single primitive types use "value" field for storage but param name in set call
        params = [{"name": "entityId", "type": "string", "required": True}]
        result = generate_request_model("test", params, [])
        
        # Should use "value" field for single primitive
        self.assertIn("std::string value;", result)
        # Write method uses param name in set call
        self.assertIn('object.set<std::string>("entityId", entityId);', result)

    def test_multiple_params(self):
        """Test request model with multiple parameters."""
        params = [
            {"name": "entityId", "type": "string", "required": True},
            {"name": "progress", "type": "double", "required": True},
        ]
        result = generate_request_model("test", params, [])
        
        self.assertIn("std::string entityId;", result)
        self.assertIn("double progress;", result)
        self.assertIn('object.set<std::string>("entityId", entityId);', result)
        self.assertIn('object.set<double>("progress", progress);', result)

    def test_enum_param(self):
        """Test request model with enum parameter."""
        # Provide module_types with enum definition
        module_types = [{"name": "AgePolicy", "kind": "enum"}]
        params = [{"name": "agePolicy", "$ref": "#/types/AgePolicy", "required": True}]
        result = generate_request_model("test", params, module_types)
        
        self.assertIn("AgePolicy agePolicy;", result)
        # With module_types, enum uses ToString conversion
        self.assertIn("AgePolicyToString(agePolicy)", result)

    def test_optional_enum_param(self):
        """Test request model with optional enum parameter."""
        # Provide module_types with enum definition
        module_types = [{"name": "AgePolicy", "kind": "enum"}]
        params = [{"name": "agePolicy", "$ref": "#/types/AgePolicy", "required": False}]
        result = generate_request_model("test", params, module_types)
        
        self.assertIn("std::optional<AgePolicy> agePolicy;", result)
        # With module_types, optional enum uses .value() with ToString conversion
        self.assertIn("if (agePolicy.has_value())", result)
        self.assertIn("AgePolicyToString(agePolicy.value())", result)

    def test_array_param(self):
        """Test request model with array parameter."""
        params = [{"name": "languages", "type": "array", "items": {"type": "string"}, "required": True}]
        result = generate_request_model("test", params, [])
        
        self.assertIn("std::vector<std::string> languages;", result)
        self.assertIn("object.set<std::vector<std::string>>(\"languages\", languages);", result)


class TestGenerateWriteMethod(unittest.TestCase):
    """Test the generate_write_method function."""

    def test_primitive_field(self):
        """Test write method for primitive field."""
        type_def = {
            "properties": [
                {"name": "enabled", "type": "bool", "required": True}
            ]
        }
        result = generate_write_method(type_def)
        
        self.assertIn('object.set<bool>("enabled", enabled);', result)

    def test_optional_primitive_field(self):
        """Test write method for optional primitive field."""
        type_def = {
            "properties": [
                {"name": "enabled", "type": "bool", "required": False}
            ]
        }
        result = generate_write_method(type_def)
        
        self.assertIn("if (enabled.has_value())", result)
        self.assertIn('object.set<bool>("enabled", enabled.value());', result)

    def test_enum_field(self):
        """Test write method for enum field."""
        type_def = {
            "properties": [
                {"name": "type", "$ref": "#/types/ErrorType", "required": True}
            ]
        }
        # Provide module_types with enum definition
        module_types = [{"name": "ErrorType", "kind": "enum"}]
        result = generate_write_method(type_def, module_types=module_types)
        
        self.assertIn("ErrorTypeToString(type)", result)

    def test_array_field(self):
        """Test write method for array field."""
        type_def = {
            "properties": [
                {"name": "languages", "type": "array", "items": {"type": "string"}, "required": True}
            ]
        }
        result = generate_write_method(type_def)
        
        self.assertIn("object.set<std::vector<std::string>>(\"languages\", languages);", result)


class TestGenerateReadMethod(unittest.TestCase):
    """Test the generate_read_method function."""

    def test_primitive_field(self):
        """Test read method for primitive field."""
        type_def = {
            "properties": [
                {"name": "enabled", "type": "bool", "required": True}
            ]
        }
        result = generate_read_method(type_def)
        
        self.assertIn('if (object.has("enabled"))', result)
        self.assertIn('enabled = object.get<bool>("enabled");', result)

    def test_enum_field(self):
        """Test read method for enum field."""
        type_def = {
            "properties": [
                {"name": "type", "$ref": "#/types/ErrorType", "required": True}
            ]
        }
        # Provide module_types with enum definition
        module_types = [{"name": "ErrorType", "kind": "enum"}]
        result = generate_read_method(type_def, module_types=module_types)
        
        self.assertIn("ErrorTypeFromString(object.get<std::string>(\"type\"));", result)

    def test_array_field(self):
        """Test read method for array field."""
        type_def = {
            "properties": [
                {"name": "languages", "type": "array", "items": {"type": "string"}, "required": True}
            ]
        }
        result = generate_read_method(type_def)
        
        self.assertIn('object.get<std::vector<std::string>>("languages");', result)


if __name__ == "__main__":
    unittest.main()
