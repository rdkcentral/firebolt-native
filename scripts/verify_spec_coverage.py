#!/usr/bin/env python3
"""
Spec-coverage verifier for generated C++ client modules.

Parses a module spec's YAML frontmatter and asserts that every declared
surface element appears in the generated header and implementation:

  - properties[].name  -> Get<Name>() method + "<module>.<name>" wire string
  - actions[].name     -> <Name>() method + "<module>.<name>" wire string
  - events[].name      -> On<Name>() method + "<module>.<name>" wire string
  - types[].name       -> <Name> type declaration in the header

Naming follows openspec/specs/_meta/core/generation.md section 6.
Platform-filtered items (platform: web) are skipped.

Usage:
    verify_spec_coverage.py --spec <spec.md> --header <Module.h> --impl <Module.cpp>

Exit status is 0 when coverage is complete, 1 otherwise.
"""

import argparse
import re
import sys
from pathlib import Path

import yaml


def parse_frontmatter(path: Path) -> dict:
    """Extract and parse the YAML frontmatter block from a spec.md file."""
    text = path.read_text()
    lines = text.splitlines()
    if not lines or lines[0].strip() != "---":
        raise ValueError(f"{path}: no YAML frontmatter found")
    end = None
    for i in range(1, len(lines)):
        if lines[i].strip() == "---":
            end = i
            break
    if end is None:
        raise ValueError(f"{path}: unterminated YAML frontmatter")
    return yaml.safe_load("\n".join(lines[1:end])) or {}


def included(item: dict, module_platform: str) -> bool:
    """Apply platform filtering: web items are excluded from the native surface."""
    platform = item.get("platform", module_platform)
    return platform in ("native", "both")


def cap_first_lower_rest(name: str) -> str:
    """generation.md naming: first char upper, rest lowercased."""
    if not name:
        return name
    return name[0].upper() + name[1:].lower()


SINGULAR = {"properties": "property", "actions": "action", "events": "event"}


def method_name(kind: str, name: str) -> str:
    kind = SINGULAR.get(kind, kind)
    if kind == "property":
        return "Get" + cap_first_lower_rest(name)
    if kind == "action":
        return cap_first_lower_rest(name)
    if kind == "event":
        stripped = name[2:] if name.startswith("on") and len(name) > 2 else name
        return "On" + stripped[0].upper() + stripped[1:] if stripped else "On" + name
    raise ValueError(kind)


def version_suffix(item: dict, baseline: str) -> str:
    version = item.get("version")
    return version if version and version != baseline else ""


def collect_surface(spec: dict) -> list:
    """Return (kind, name, cpp_method_base, version_suffix) for each surface item."""
    module_platform = spec.get("platform", "both")
    baseline = spec.get("baseline", "V1")
    surface = []
    for kind in ("properties", "actions", "events"):
        for item in spec.get(kind) or []:
            if not included(item, module_platform):
                continue
            name = item.get("name")
            if not name:
                continue
            surface.append((kind, name, method_name(kind, name), version_suffix(item, baseline)))
    return surface


def check_header(header_text: str, surface: list, types: list, module: str) -> list:
    """Assert method/type declarations exist in the header. Returns failure strings."""
    failures = []
    for kind, name, base, vsuffix in surface:
        # Versioned items must declare the suffixed method (e.g., WatchedV2);
        # an optional suffix would let the inherited baseline method
        # (Watched) satisfy a V2 requirement and mask a missing V2 surface.
        pattern = re.compile(r"\b" + re.escape(base + vsuffix) + r"\s*\(")
        if not pattern.search(header_text):
            failures.append(f"header: missing {kind} method for '{name}' (expected ~{base}{vsuffix}())")
    for t in types:
        name = t.get("name")
        if not name:
            continue
        if not re.search(r"\b(struct|class|enum)\s+" + re.escape(name) + r"\b", header_text):
            failures.append(f"header: missing type declaration '{name}'")
    # Module interface and handle accessor sanity checks
    if module:
        for token in (f"I{module}", f"{module}(", f"Get{module}Handle"):
            if token not in header_text:
                failures.append(f"header: missing module surface token '{token}'")
    return failures


def check_impl(impl_text: str, module_lower: str, surface: list) -> list:
    """Assert wire names appear in the implementation. Returns failure strings."""
    failures = []
    for kind, name, _base, _vsuffix in surface:
        wire = f'"{module_lower}.{name}"'
        if wire not in impl_text:
            failures.append(f"impl: missing wire name {wire} for {kind} '{name}'")
    return failures


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--spec", required=True, type=Path, help="Path to module spec.md")
    parser.add_argument("--header", required=True, type=Path, help="Path to generated module header")
    parser.add_argument("--impl", required=True, type=Path, help="Path to generated module implementation")
    args = parser.parse_args()

    spec = parse_frontmatter(args.spec)
    module = spec.get("module")
    if not module:
        print(f"error: {args.spec} has no 'module' field", file=sys.stderr)
        return 1
    module_lower = module.lower()

    surface = collect_surface(spec)
    module_platform = spec.get("platform", "both")
    types = [t for t in (spec.get("types") or []) if included(t, module_platform) and t.get("name")]

    header_text = args.header.read_text()
    impl_text = args.impl.read_text()

    failures = check_header(header_text, surface, types, module) + check_impl(impl_text, module_lower, surface)

    total = len(surface) + len(types) + 3
    if failures:
        print(f"FAIL {args.spec}: {len(failures)} coverage gap(s) "
              f"({total - len(failures)}/{total} elements found)")
        for f in failures:
            print(f"  - {f}")
        return 1

    print(f"OK {args.spec}: full coverage ({total} elements)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
