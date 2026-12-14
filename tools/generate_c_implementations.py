#!/usr/bin/env python3
"""
Firebolt C API Implementation Generator

Generates C++ wrapper implementations from existing C headers and C++ interfaces,
applying validated patterns from the C API pilot.
"""

import argparse
import sys
from pathlib import Path


def check_dependencies():
    """Verify required dependencies are installed."""
    missing = []
    
    try:
        import jinja2
    except ImportError:
        missing.append("jinja2 (install with: pip install jinja2)")
    
    if missing:
        print("Error: Missing required dependencies:", file=sys.stderr)
        for dep in missing:
            print(f"  - {dep}", file=sys.stderr)
        print("\nInstall from scripts/requirements.txt:", file=sys.stderr)
        print("  pip install -r scripts/requirements.txt", file=sys.stderr)
        sys.exit(1)


def discover_c_headers(headers_dir: Path) -> list[Path]:
    """Discover C header files in the specified directory."""
    if not headers_dir.exists():
        print(f"Error: C headers directory not found: {headers_dir}", file=sys.stderr)
        sys.exit(1)
    
    # Expected interface headers (excluding version.h, client.h, transport.h, shared.h)
    expected_interfaces = {
        "firebolt_accessibility.h",
        "firebolt_advertising.h",
        "firebolt_discovery.h",
        "firebolt_device.h",
        "firebolt_actions.h",
        "firebolt_appsession.h",
        "firebolt_audio.h",
        "firebolt_audiooutput.h",
        "firebolt_display.h",
        "firebolt_lifecycle2.h",
        "firebolt_localization.h",
        "firebolt_metrics.h",
        "firebolt_network.h",
        "firebolt_presentation.h",
        "firebolt_speechsynthesis.h",
        "firebolt_stats.h",
        "firebolt_texttospeech.h",
        "firebolt_videooutput.h",
        "firebolt_window.h",
    }
    
    found_headers = set()
    all_headers = []
    
    for header_path in headers_dir.glob("*.h"):
        if header_path.name in expected_interfaces:
            found_headers.add(header_path.name)
            all_headers.append(header_path)
    
    missing = expected_interfaces - found_headers
    if missing:
        print("Warning: Missing expected interface headers:", file=sys.stderr)
        for h in sorted(missing):
            print(f"  - {h}", file=sys.stderr)
    
    print(f"Found {len(found_headers)}/{len(expected_interfaces)} interface headers")
    return all_headers


def parse_c_header(header_path: Path) -> dict:
    """Parse C header file using regex to extract function declarations and struct definitions."""
    import re
    
    # Read header content
    with open(header_path, 'r') as f:
        content = f.read()
    
    # Extract interface handle type (e.g., "typedef void* firebolt_device_handle_t;")
    # Look for the interface-specific handle, not the generic firebolt_client_handle_t
    handle_type = None
    header_name = header_path.stem.replace("firebolt_", "")
    handle_pattern = rf'typedef\s+void\*\s+firebolt_{header_name}_handle_t\s*;'
    handle_match = re.search(handle_pattern, content)
    if handle_match:
        handle_type = f"firebolt_{header_name}_handle_t"
    
    # Extract function declarations with full signatures
    functions = []
    # Pattern for async methods: void func_name(handle, result_storage, callback, user_data, timeout_ms);
    async_pattern = r'void\s+(\w+)\s*\(\s*(\w+_handle_t)\s+\w+\s*,\s*([^*]+)\*\s+(\w+)\s*,\s*(\w+_callback_t)\s+\w+\s*,\s*void\*\s+\w+\s*,\s*uint32_t\s+\w+\s*\)\s*;'
    for match in re.finditer(async_pattern, content):
        func_name = match.group(1)
        result_type = match.group(3).strip()
        callback_type = match.group(5)
        # Skip lifecycle functions
        if func_name not in ['create', 'destroy'] and not func_name.startswith('__'):
            functions.append({
                "name": func_name,
                "is_async": True,
                "result_type": result_type,
                "callback_type": callback_type,
            })
    
    # Pattern for event subscriptions: firebolt_subscription_handle_t firebolt_module_on_event(handle, event_storage, event_callback, user_data);
    # Handle type is more complex (e.g., firebolt_accessibility_handle_t), use \S+_handle_t
    event_pattern = r'firebolt_subscription_handle_t\s+(\w+_on_\w+)\s*\(\s*\S+_handle_t\s+\w+\s*,\s*([^*]+)\*\s+(\w+)\s*,\s*(\w+_event_callback_t)\s+\w+\s*,\s*void\*\s+\w+\s*\)\s*;'
    # Also try the old uint64_t pattern for backward compatibility during transition
    event_pattern_old = r'uint64_t\s+(\w+_on_\w+)\s*\(\s*\S+_handle_t\s+\w+\s*,\s*([^*]+)\*\s+(\w+)\s*,\s*(\w+_event_callback_t)\s+\w+\s*,\s*void\*\s+\w+\s*\)\s*;'
    
    for match in re.finditer(event_pattern, content):
        func_name = match.group(1)
        event_type = match.group(2).strip()
        callback_type = match.group(4)
        functions.append({
            "name": func_name,
            "is_event": True,
            "event_type": event_type,
            "callback_type": callback_type,
        })
    
    # Try old pattern for compatibility
    for match in re.finditer(event_pattern_old, content):
        func_name = match.group(1)
        event_type = match.group(2).strip()
        callback_type = match.group(4)
        functions.append({
            "name": func_name,
            "is_event": True,
            "event_type": event_type,
            "callback_type": callback_type,
        })
    
    # Extract struct definitions and their fields
    structs = []
    struct_pattern = r'typedef\s+struct\s*\{([^}]+)\}\s+(\w+_t)\s*;'
    for match in re.finditer(struct_pattern, content, re.DOTALL):
        struct_body = match.group(1)
        struct_name = match.group(2)
        
        # Extract fields from struct body
        fields = []
        for line in struct_body.split('\n'):
            line = line.strip()
            # Pattern: type field_name;  // comment
            field_pattern = r'(\w+(?:\s*\*?)?)\s+(\w+)\s*;'
            field_match = re.search(field_pattern, line)
            if field_match:
                fields.append({
                    "type": field_match.group(1),
                    "name": field_match.group(2),
                })
        
        structs.append({
            "name": struct_name,
            "fields": fields,
        })
    
    # Extract callback type definitions
    callbacks = []
    # Pattern: typedef void (*callback_name)(params);
    callback_pattern = r'typedef\s+void\s+\(\s*\*\s*(\w+)\s*\)\s*\([^)]*\)\s*;'
    for match in re.finditer(callback_pattern, content):
        callback_name = match.group(1)
        if 'callback' in callback_name.lower():
            callbacks.append(callback_name)
    
    return {
        "functions": functions,
        "structs": structs,
        "handle_type": handle_type,
        "callbacks": callbacks,
    }


def discover_cpp_headers(headers_dir: Path) -> list[Path]:
    """Discover C++ interface header files in the specified directory."""
    if not headers_dir.exists():
        print(f"Error: C++ headers directory not found: {headers_dir}", file=sys.stderr)
        sys.exit(1)
    
    # Expected C++ interface headers (matching the C headers)
    expected_interfaces = {
        "Accessibility.h",
        "Advertising.h",
        "Discovery.h",
        "Device.h",
        "Actions.h",
        "AppSession.h",
        "Audio.h",
        "AudioOutput.h",
        "Display.h",
        "Lifecycle2.h",  # Lifecycle2 in both C and C++
        "Localization.h",
        "Metrics.h",
        "Network.h",
        "Presentation.h",
        "SpeechSynthesis.h",
        "Stats.h",
        "TextToSpeech.h",
        "VideoOutput.h",
        "Window.h",
    }
    
    found_headers = set()
    all_headers = []
    
    for header_path in headers_dir.glob("*.h"):
        header_name = header_path.name
        
        if header_name in expected_interfaces:
            found_headers.add(header_name)
            all_headers.append(header_path)
    
    missing = expected_interfaces - found_headers
    if missing:
        print("Warning: Missing expected C++ interface headers:", file=sys.stderr)
        for h in sorted(missing):
            print(f"  - {h}", file=sys.stderr)
    
    print(f"Found {len(found_headers)}/{len(expected_interfaces)} C++ interface headers")
    return all_headers


def has_todo_implementation(impl_path: Path) -> bool:
    """Check if an implementation file contains TODO placeholders."""
    if not impl_path.exists():
        return True  # File doesn't exist, should generate
    
    with open(impl_path, 'r') as f:
        content = f.read()
    
    # Check for TODO comments in function bodies
    # A simple check: if most function bodies contain "TODO", consider it a placeholder
    todo_count = content.count("// TODO")
    return todo_count > 5  # Heuristic: more than 5 TODOs means placeholder


def should_generate_function(impl_path: Path, func_name: str) -> bool:
    """Check if a specific function should be generated (has TODO placeholder)."""
    if not impl_path.exists():
        return True
    
    with open(impl_path, 'r') as f:
        content = f.read()
    
    # Simple heuristic: if the function has a TODO comment, it should be regenerated
    # Look for pattern like "// TODO: function_name" or TODO in the function body
    lines = content.split('\n')
    in_function = False
    for line in lines:
        if func_name in line and '(' in line:
            in_function = True
        elif in_function:
            if '// TODO' in line:
                return True
            elif '}' in line and 'return' not in line:
                in_function = False
    
    return False


def generate_interface(c_header: Path, cpp_header: Path, output_dir: Path, dry_run: bool = False) -> bool:
    """Generate C++ wrapper implementation for an interface."""
    import jinja2

    # Parse headers
    c_parsed = parse_c_header(c_header)
    cpp_parsed = parse_cpp_header(cpp_header)

    # Prepare template context
    module_name = c_header.stem.replace("firebolt_", "").replace("_", " ").title()
    module_lower = c_header.stem.replace("firebolt_", "")
    header_name = c_header.name
    interface_handle = c_parsed.get('handle_type', f'firebolt_{module_lower}_handle_t')

    # Map C++ interface name
    cpp_interface_name = cpp_header.name

    # Extract namespace module (e.g., "device" from "firebolt::core::device")
    namespace_parts = cpp_parsed.get('namespace', '').split('::')
    namespace_module = namespace_parts[-1] if namespace_parts else module_lower.lower()

    # Fallback: if namespace not detected, use module_lower
    if not namespace_module:
        namespace_module = module_lower.lower()

    # Calculate packed semver: (MAJOR << 16 | MINOR << 8 | PATCH)
    # For version 9.0.0: (9 << 16 | 0 << 8 | 0) = 589824
    api_version_major = 9
    api_version_minor = 0
    api_version_patch = 0
    packed_version = (api_version_major << 16) | (api_version_minor << 8) | api_version_patch

    context = {
        "module_name": module_name,
        "module_lower": module_lower,
        "header_name": header_name,
        "cpp_interface_name": cpp_interface_name,
        "interface_handle": interface_handle,
        "interface_class": cpp_parsed.get('interface_class', module_name),
        "interface_class_lower": cpp_parsed.get('interface_class', module_name).lower(),
        "namespace_module": namespace_module,
        "api_version_packed": packed_version,
        "functions": c_parsed.get('functions', []),
        "struct_types": [s['name'] for s in c_parsed.get('structs', [])],
        "create_function_name": f"firebolt_{module_lower}_create",
        "destroy_function_name": f"firebolt_{module_lower}_destroy",
        "version_info_function_name": f"firebolt_{module_lower}_get_version_info",
    }

    # Load template
    template_dir = Path(__file__).parent / "templates"
    env = jinja2.Environment(loader=jinja2.FileSystemLoader(template_dir))
    template = env.get_template("cpp_impl.j2")

    # Render
    output = template.render(**context)

    # Write output
    output_path = output_dir / f"firebolt_{module_lower}.cpp"

    if dry_run:
        print(f"[DRY RUN] Would write: {output_path}")
        print(f"[DRY RUN] Generated {len(output)} characters")
    else:
        output_path.parent.mkdir(parents=True, exist_ok=True)
        with open(output_path, 'w') as f:
            f.write(output)
        print(f"Generated: {output_path}")

    return True


def generate_test_stub(c_header: Path, cpp_header: Path, output_dir: Path, dry_run: bool = False) -> bool:
    """Generate test stub for an interface."""
    import jinja2

    # Parse C header (we only need basic info for test stub)
    c_parsed = parse_c_header(c_header)

    # Prepare template context
    module_name = c_header.stem.replace("firebolt_", "").replace("_", " ").title()
    module_lower = c_header.stem.replace("firebolt_", "")
    header_name = c_header.name
    interface_handle = c_parsed.get('handle_type', f'firebolt_{module_lower}_handle_t')

    context = {
        "module_name": module_name,
        "module_lower": module_lower,
        "header_name": header_name,
        "interface_handle": interface_handle,
        "create_function_name": f"firebolt_{module_lower}_create",
        "destroy_function_name": f"firebolt_{module_lower}_destroy",
        "version_info_function_name": f"firebolt_{module_lower}_get_version_info",
    }

    # Load template
    template_dir = Path(__file__).parent / "templates"
    env = jinja2.Environment(loader=jinja2.FileSystemLoader(template_dir))
    template = env.get_template("test_stub.j2")

    # Render
    output = template.render(**context)

    # Write output
    output_path = output_dir / f"test_{module_lower}.cpp"

    if dry_run:
        print(f"[DRY RUN] Would write: {output_path}")
        print(f"[DRY RUN] Generated {len(output)} characters")
    else:
        output_path.parent.mkdir(parents=True, exist_ok=True)
        with open(output_path, 'w') as f:
            f.write(output)
        print(f"Generated: {output_path}")

    return True


def parse_cpp_header(header_path: Path) -> dict:
    """Parse C++ interface header using regex to extract interface class and methods."""
    import re
    
    # Read header content
    with open(header_path, 'r') as f:
        content = f.read()
    
    # Extract namespace (e.g., namespace firebolt::core::device)
    namespace = None
    namespace_pattern = r'namespace\s+(\w+)\s*\{'
    for match in re.finditer(namespace_pattern, content):
        ns = match.group(1)
        if ns.lower() in ['accessibility', 'advertising', 'discovery', 'device', 'actions', 'appsession', 'audio', 'audiooutput', 
                         'display', 'lifecycle', 'lifecycle2', 'localization', 'metrics', 
                         'network', 'presentation', 'speechsynthesis', 'stats', 
                         'texttospeech', 'videooutput', 'window']:
            namespace = f"firebolt::core::{ns}"
            break
    
    # Extract interface class name
    interface_class = None
    # Pattern: class Advertising : public IAdvertising
    class_pattern = r'class\s+(\w+)\s*:\s*public\s+I\w+'
    class_match = re.search(class_pattern, content)
    if class_match:
        interface_class = class_match.group(1)
    
    # Extract method signatures from IDevice interface
    methods = []
    # Pattern: virtual FireboltOperation<T> MethodName(params) = 0;
    method_pattern = r'virtual\s+FireboltOperation<([^>]+)>\s+(\w+)\s*\([^)]*\)\s*(?:const)?\s*= 0;'
    for match in re.finditer(method_pattern, content):
        return_type = match.group(1)
        method_name = match.group(2)
        methods.append({
            "name": method_name,
            "return_type": return_type,
            "is_async": True,
        })
    
    # Also look for subscription methods
    sub_pattern = r'virtual\s+FireboltSubscription\s+(\w+)\s*\([^)]*\)\s*(?:const)?\s*= 0;'
    for match in re.finditer(sub_pattern, content):
        method_name = match.group(1)
        methods.append({
            "name": method_name,
            "is_subscription": True,
        })
    
    return {
        "namespace": namespace,
        "interface_class": interface_class,
        "methods": methods,
    }


# Type mapping from C++ types to C types
CPP_TO_C_TYPE_MAP = {
    "bool": "bool",
    "std::string": "const char*",
    "string": "const char*",
    "int64_t": "int64_t",
    "uint64_t": "uint64_t",
    "double": "double",
    "float": "float",
    "int": "int32_t",
    "unsigned int": "uint32_t",
}


def map_cpp_to_c_type(cpp_type: str) -> str:
    """Map C++ type to corresponding C type."""
    # Handle template types like std::string
    if cpp_type.startswith("std::"):
        cpp_type = cpp_type[5:]
    
    result = CPP_TO_C_TYPE_MAP.get(cpp_type)
    if result is None:
        print(f"Warning: Unmapped C++ type: {cpp_type}, defaulting to const char*", file=sys.stderr)
        return "const char*"  # Default to string
    return result


def is_enum_type(cpp_type: str) -> bool:
    """Check if a C++ type is an enum class."""
    # This is a simple check - in practice we'd need to parse the header to detect enums
    # For now, we'll assume types ending with "Class" or known enum names are enums
    enum_like_names = ["DeviceClass"]
    return any(enum_name in cpp_type for enum_name in enum_like_names)


def is_array_type(cpp_type: str) -> bool:
    """Check if a C++ type is an array (std::vector)."""
    return cpp_type.startswith("std::vector")


def is_struct_type(cpp_type: str, parsed_header: dict) -> bool:
    """Check if a C++ type is a struct defined in the header."""
    # Check if the type matches any struct names found in the C header
    struct_names = [s['name'] for s in parsed_header.get('structs', [])]
    # Strip _t suffix for comparison
    return any(cpp_type == s.replace('_t', '') for s in struct_names)


def main():
    check_dependencies()
    
    parser = argparse.ArgumentParser(
        description="Generate C++ wrapper implementations from C headers and C++ interfaces"
    )
    parser.add_argument(
        "--c-headers-dir",
        type=Path,
        default=Path("include/firebolt/c"),
        help="Directory containing C header files"
    )
    parser.add_argument(
        "--cpp-headers-dir",
        type=Path,
        default=Path("include/firebolt/core"),
        help="Directory containing C++ interface headers"
    )
    parser.add_argument(
        "--output-dir",
        type=Path,
        default=Path("src/c"),
        help="Directory to write generated C++ implementations"
    )
    parser.add_argument(
        "--test-output-dir",
        type=Path,
        default=Path("tests/c"),
        help="Directory to write generated test stubs"
    )
    parser.add_argument(
        "--dry-run",
        action="store_true",
        help="Preview changes without writing files"
    )
    parser.add_argument(
        "--interfaces",
        nargs="+",
        help="Specific interfaces to generate (default: all pending)"
    )
    parser.add_argument(
        "--skip-deps-check",
        action="store_true",
        help="Skip dependency check (for development)"
    )
    parser.add_argument(
        "--generate-tests",
        action="store_true",
        help="Generate test stubs instead of implementations"
    )

    args = parser.parse_args()

    if not args.skip_deps_check:
        check_dependencies()

    print("C API Implementation Generator")
    print(f"C headers dir: {args.c_headers_dir}")
    print(f"C++ headers dir: {args.cpp_headers_dir}")
    print(f"Output dir: {args.output_dir}")
    print(f"Test output dir: {args.test_output_dir}")
    print(f"Dry run: {args.dry_run}")

    # Discover C headers
    c_headers = discover_c_headers(args.c_headers_dir)
    
    # Discover C++ headers
    cpp_headers = discover_cpp_headers(args.cpp_headers_dir)
    
    # Build a mapping from C header to C++ header
    header_map = {}
    for c_header in c_headers:
        module_lower = c_header.stem.replace("firebolt_", "")
        # Find matching C++ header
        cpp_header = None
        for h in cpp_headers:
            if module_lower.lower() in h.name.lower():
                cpp_header = h
                break
        if cpp_header:
            header_map[c_header] = cpp_header
        else:
            print(f"Warning: No C++ header found for {c_header.name}", file=sys.stderr)
    
    # Generate implementations or test stubs for all interfaces
    generated_count = 0
    for c_header, cpp_header in header_map.items():
        if args.interfaces and c_header.stem.replace("firebolt_", "") not in [i.replace("_", "") for i in args.interfaces]:
            continue

        if args.generate_tests:
            print(f"\nGenerating test stub for {c_header.name}...")
            success = generate_test_stub(c_header, cpp_header, args.test_output_dir, dry_run=args.dry_run)
        else:
            print(f"\nGenerating implementation for {c_header.name}...")
            success = generate_interface(c_header, cpp_header, args.output_dir, dry_run=args.dry_run)
        if success:
            generated_count += 1

    if args.generate_tests:
        print(f"\nGenerated {generated_count} test stub(s)")
    else:
        print(f"\nGenerated {generated_count} implementation(s)")
    
    if not args.dry_run:
        print("Note: Generated code contains MANUAL REVIEW comments for async operations and event subscriptions.")
        print("      These sections require manual completion to handle FireboltOperation<T> properly.")
    
    return 0


if __name__ == "__main__":
    sys.exit(main())
