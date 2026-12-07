# Design

## Context

The Firebolt Native C++ client uses a spec-driven header generator (`scripts/generate_headers.py`) that reads YAML specs from `openspec/specs/api/core/` and generates C++ headers in `include/firebolt/core/`. The generator already supports:
- YAML frontmatter parsing (module metadata, types, properties, actions, events)
- Platform filtering (native, both, web-only)
- Type mapping to C++ (bool, string, unsigned, double, arrays, enums, objects)
- Enum serialization with safe identifiers and toString/fromString helpers
- Optional parameters as std::optional<T>
- CRTP-based model structs with write/read methods
- Interface and implementation class generation
- Integration test generation

The generator requires no modifications - all new specs follow existing patterns.

## Goals / Non-Goals

**Goals:**
- Generate C++ headers for 8 new API modules using existing generator
- Update 8 existing module specs to add missing native-only methods and events
- Generate integration tests for all 16 affected modules
- Fix generator to properly handle enum event payloads in test generation
- Verify generated headers compile and pass tests in Docker

**Non-Goals:**
- No architectural changes to the client library
- No new dependencies or external integrations
- TextToSpeech module is deprecated in 9.0 but included for backward compatibility

## Decisions

**Spec Format Follows Existing Patterns**
- All new specs use the exact YAML structure of existing specs (Accessibility, Device, etc.)
- Enum values use wire format (e.g., "app:adult", "hdcp2.2") - generator handles safe identifier conversion
- Types defined in `types:` section with `kind: enum` or `kind: object`
- Actions use `params:` for parameters, `result:` for return type
- Properties use `result:` for getter return type
- Events use `payload:` for event data
- Platform filtering via `platform: native` on module or individual APIs

**Delta Specs for Existing Modules**
- Modified capabilities (Device, Display, Lifecycle2, Network, VideoOutput, Accessibility, Actions, Localization) use full spec replacement
- This follows the pattern from `archive/2026-12-03-extension-header-generation/specs/spec-header-generator/spec.md`
- Generator reads the updated spec file and regenerates the entire header

**Native-Only Platform**
- All new methods target native platform only (`platform: native`)
- This aligns with user requirement and avoids web-only complexity
- Generator filters web-only APIs automatically based on platform field

**Generator Fix for Enum Event Payloads**
- Current generator bug: When event payloads contain enum types, generated tests compare enum values with string literals from spec examples
- Fix: Update test generation to detect enum types and convert string values to enum values in generated test assertions
- This fix will work for both object and enum type payloads without breaking existing functionality
- Location: `scripts/generate_headers.py` test generation section

**Verification in Docker**
- Generated headers must compile in the project's Docker environment
- Integration tests must pass in Docker
- This ensures cross-platform consistency and catches generator issues early

## Risks / Trade-offs

**Risk: Generator may not handle a new spec pattern**
- Mitigation: All specs follow existing patterns verified against Accessibility, Device, Metrics specs
- Fallback: If generator fails, adjust spec to match working pattern rather than modifying generator

**Risk: Enum values with special characters may not serialize correctly**
- Mitigation: Generator already handles this (e.g., "app:adult" → AppAdult, "hdcp2.2" → Hdcp2_2)
- Verified by existing specs with similar patterns (AgePolicy, HdcpType)

**Risk: Docker build environment differences**
- Mitigation: Run full build in Docker before considering implementation complete
- Use project's existing Docker infrastructure for consistency

**Trade-off: Full spec replacement vs delta format**
- Chose full replacement for modified specs for simplicity
- Alternative would be delta format, but generator reads full spec file anyway
- No downside - git history shows the change clearly

## Migration Plan

1. **Generate headers**: Run `scripts/generate_headers.py` to generate all 12 module headers
2. **Generate tests**: Run generator with test generation to create integration tests
3. **Verify compilation**: Build project in Docker to ensure headers compile
4. **Run tests**: Execute integration tests in Docker to verify generated code works
5. **Commit artifacts**: Commit generated headers and tests to repository

**Rollback strategy**: If generation fails or tests don't pass, delete generated files and adjust specs until they work. No code is deployed until verification passes.

## Open Questions

None. The spec-driven generation workflow is well-established and all patterns are verified against existing working specs.
