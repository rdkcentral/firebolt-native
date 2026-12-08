# Design

## Context

The firebolt-js-client project already has a working VitePress documentation system that converts OpenSpec YAML specs to markdown. Firebolt-native has the same OpenSpec spec structure and a Python generator that produces C++ headers from those specs. The goal is to reuse the JS client's documentation infrastructure with adaptations for C++ syntax and native-specific content.

Current state:
- OpenSpec specs exist at `openspec/specs/api/core/` and `openspec/specs/api/extension/`
- Python generator `scripts/generate_headers.py` produces C++ headers from specs
- No documentation generation or deployment infrastructure exists
- Tests in `tests/integration/` show transport and client instantiation patterns

## Goals / Non-Goals

**Goals:**
- Auto-generate API documentation from OpenSpec specs using VitePress
- Provide C++ code examples for async and sync usage patterns
- Document CMake setup, transport initialization, and client instantiation
- Deploy documentation to GitHub Pages via GitHub Actions
- Maintain consistency with firebolt-js-client documentation style and structure

**Non-Goals:**
- Document internal types from the `shared` module (ListenResponse, FireboltError)
- Generate documentation for secure APIs (placeholder only)
- Modify OpenSpec specs or the Python header generator
- Change the C++ client implementation

## Decisions

### 1. Reuse firebolt-js-client conversion script with adaptations

**Decision**: Copy and adapt `scripts/convert-specs-to-docs.cjs` from firebolt-js-client rather than building from scratch.

**Rationale**: The existing script handles YAML parsing, VitePress frontmatter, type formatting, and example generation. Adapting it is faster than rewriting and ensures consistency with the JS client's documentation style.

**Alternatives considered**:
- Build a new Python-based converter - Would require duplicating logic and wouldn't benefit from the battle-tested JS implementation
- Use a static site generator other than VitePress - Would break consistency with the JS client and require more learning curve

### 2. Filter by platform for native-specific content

**Decision**: The conversion script will filter OpenSpec specs to keep only `platform: native` or `platform: both`, excluding `platform: web`.

**Rationale**: Firebolt-native is a C++ client for native platforms. Web-specific APIs don't apply and would confuse users.

**Alternatives considered**:
- Document all platforms and mark web APIs as "not supported" - Adds clutter and maintenance burden
- Use the same filtering as JS client (exclude native) - Would result in empty documentation since native-only APIs would be excluded

### 3. Hierarchical documentation structure

**Decision**: Organize documentation as `docs/api-docs/api/core/<module>.md` and `docs/api-docs/api/extension/<name>/index.md`.

**Rationale**: This mirrors the OpenSpec spec structure and allows for future expansion if extensions need multiple pages. The hierarchical structure is more maintainable than a flat list.

**Alternatives considered**:
- Flat structure under `docs/api-docs/` - Would become unwieldy as more extensions are added
- Single-page per surface (core/extension/secure) - Would make individual modules harder to navigate

### 4. Main landing page for setup information

**Decision**: Create a comprehensive `docs/api-docs/index.md` that documents CMake setup, transport initialization, and client instantiation. Each module page links back to this landing page instead of repeating setup information.

**Rationale**: Setup information is common across all modules. Centralizing it avoids duplication and makes updates easier. The landing page serves as the entry point for new users.

**Alternatives considered**:
- Repeat setup in every module page - Creates maintenance burden and inconsistency
- Put setup in a separate README - Would be disconnected from the documentation navigation

### 5. Simplified code examples with comments

**Decision**: Generate minimal code examples with inline comments rather than complete working programs.

**Rationale**: The purpose is to show API usage patterns, not provide copy-paste code. Minimal examples are easier to understand and maintain.

**Alternatives considered**:
- Complete working examples with includes and error handling - Would make documentation verbose and harder to read
- No code examples, only descriptions - Would leave users guessing about syntax

### 6. Normalize all module versions to 9.0

**Decision**: Display version 9.0 for all modules in documentation, regardless of what the spec file says.

**Rationale**: The native client targets Firebolt 9. Showing different versions (e.g., NRDP 1.0) would confuse users about compatibility.

**Alternatives considered**:
- Show actual versions from specs - Would create confusion about version compatibility
- Don't show versions at all - Would lose useful information for users tracking API evolution

### 7. GitHub Actions deployment based on current branch

**Decision**: Deploy documentation from the current branch to a subdirectory in GitHub Pages. Once ready, map to the develop branch.

**Rationale**: This allows testing the documentation deployment before promoting it to the official develop branch. Branch-based deployment provides flexibility for previewing changes.

**Alternatives considered**:
- Deploy only from develop/main - Would make it harder to test documentation changes
- Use a separate docs repository - Would add complexity and break the single-repo workflow

## Risks / Trade-offs

**Risk**: Conversion script may not handle all C++ type mappings correctly (e.g., complex nested types, templates).

**Mitigation**: Start with core modules first, verify output manually, and iteratively fix the conversion script. The JS client script is already robust, so adaptations should be minimal.

**Risk**: GitHub Actions may have permission issues deploying to rdkcentral.github.io.

**Mitigation**: Use GitHub's built-in GitHub Pages deployment action which handles permissions automatically. Test in a fork first if needed.

**Risk**: Documentation may drift from actual C++ headers if specs change but documentation isn't regenerated.

**Mitigation**: Make documentation generation part of the CI/CD pipeline so it runs on every push. Documentation will always be in sync with specs.

**Trade-off**: Adding Node.js and npm as dependencies increases the toolchain complexity for the project.

**Mitigation**: These are only needed for documentation generation, not for building the C++ client itself. The impact on developers is minimal since they don't need to run documentation generation locally.

## Migration Plan

1. **Phase 1 - Infrastructure**: Create `package.json`, set up VitePress config, copy icon from JS client
2. **Phase 2 - Conversion Script**: Adapt the conversion script, test on a few core modules
3. **Phase 3 - Content Generation**: Generate all module pages, create landing page
4. **Phase 4 - GitHub Actions**: Set up workflow, test deployment from current branch
5. **Phase 5 - Verification**: Test locally, verify GitHub Pages deployment, iterate on styling
6. **Phase 6 - Promotion**: Map deployment to develop branch once verified

**Rollback strategy**: If GitHub Pages deployment fails or causes issues, delete the workflow file and the docs directory. The C++ client itself is unaffected.

## Open Questions

None - all design decisions are settled and can be implemented as specified.
