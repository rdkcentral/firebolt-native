# Proposal

## Why

Firebolt Native C++ client lacks API documentation, making it difficult for developers to discover and use the library. The firebolt-js-client already has comprehensive GitHub Pages documentation using VitePress, but there is no equivalent for the native C++ client. This creates an onboarding barrier and reduces adoption of the native SDK.

## What Changes

- Add GitHub Pages documentation infrastructure using VitePress
- Create conversion script to generate VitePress markdown from OpenSpec YAML specs
- Set up GitHub Actions workflow to automatically build and deploy documentation
- Generate documentation pages for all core APIs (Device, Metrics, Display, etc.)
- Generate documentation pages for extension APIs (NRDP, Larboard)
- Add placeholder page for secure APIs (marked as "Coming Soon")
- Include C++ code examples for async and sync usage patterns
- Document CMake setup, transport initialization, and client instantiation

## Capabilities

### New Capabilities

None - this is a documentation/tooling change that does not alter system behavior.

### Modified Capabilities

None - no spec-level behavior changes.

## Impact

- **New dependencies**: Node.js, npm, VitePress, js-yaml (for documentation generation only)
- **New files**:
  - `package.json` - npm dependencies and scripts
  - `docs/` directory - VitePress documentation source
  - `scripts/convert-specs-to-docs.cjs` - Spec-to-markdown conversion script
  - `.github/workflows/docs.yml` - GitHub Actions workflow for deployment
- **Deployment**: Documentation will be deployed to `rdkcentral.github.io/firebolt-native/api-docs/`
- **Build time**: Documentation generation will add ~30 seconds to CI/CD pipeline
- **Maintenance**: Documentation auto-updates when OpenSpec specs change
