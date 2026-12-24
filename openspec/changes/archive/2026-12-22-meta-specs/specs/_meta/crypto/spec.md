# Spec Delta

## Purpose

Narrows the crypto meta-specification to crypto-specific standards now that cross-surface standards are owned by `_meta/common`.

## REMOVED Requirements

### Requirement: Pimpl Pattern for ABI Compatibility
**Reason**: Generalized to all surfaces; the normative requirement now lives in `_meta/common` as "Pimpl Pattern for ABI Stability" with identical SHALL semantics plus consumer-compatibility scenarios.
**Migration**: Crypto implementations conform to `_meta/common`; crypto-specific reference material remains in `patterns.md`.

### Requirement: No Dependency on firebolt-common Templates
**Reason**: The underlying rule — no template instantiations at the library boundary — is generalized in `_meta/common` as "No Templates at the Library Boundary" and applies to every surface, not only crypto's relationship to firebolt-common.
**Migration**: Crypto code continues to avoid template-based public APIs per `_meta/common`; the crypto-specific rationale is preserved in `operations.md`.
