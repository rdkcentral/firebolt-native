# Proposal

## Why

The documentation generator currently uses an outdated `{Module}Interface(client)` pattern that doesn't match the actual generated code. The C++ generator now creates versioned handle functions (e.g., `GetDiscoveryHandle()`, `GetDiscoveryV2Handle()`), but the documentation doesn't reflect this. Additionally, the documentation lacks version awareness - it doesn't distinguish between V1 and V2 features, doesn't explain how to choose between versioned handles, and doesn't include extension library setup instructions. This creates confusion for developers trying to use versioned APIs like Discovery.

## What Changes

- Update `scripts/convert-specs-to-docs.cjs` to detect versioned modules by parsing `version` tags from OpenSpec specs
- Generate separate V1 and V2 sections for modules with multiple versions
- Use correct handle pattern: `Get{Module}Handle()` for baseline, `Get{Module}V2Handle()` for V2
- Add version badges to V2-only actions, parameters, and types
- Update setup section to explain V1 vs V2 handle selection when versioning exists
- Update `docs/index.md` to include extension library linking instructions (NRDP, Larboard)
- Add extension header include paths and handle instantiation examples

## Capabilities

None - this is a documentation/tooling change that does not alter system behavior. The versioned interface behavior was already implemented in the `generator-versioned-discovery` change.

## Impact

- **Documentation generator**: `scripts/convert-specs-to-docs.cjs` will be updated with version detection logic
- **Generated documentation**: All module pages will use correct handle patterns and show versioned sections where applicable
- **Setup documentation**: `docs/index.md` will include extension library setup instructions
- **No code changes**: This affects only documentation generation, not the C++ client implementation
