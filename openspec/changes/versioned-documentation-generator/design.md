# Design

## Context

The Python C++ header generator (`scripts/generate_headers.py`) already implements version detection and generates versioned handle functions. It parses `version` tags from OpenSpec specs (e.g., `version: V2` on actions, parameters, and types) and creates cumulative version buckets (V1 contains baseline, V2 contains V1 + V2). The generated code follows the pattern:
- `Get{Module}Handle()` for baseline (V1)
- `Get{Module}V2Handle()` for V2
- Interface inheritance: `IDiscoveryV2` extends `IDiscovery`
- Model inheritance: `WatchedParamsV2` extends `WatchedParams`

The documentation generator (`scripts/convert-specs-to-docs.cjs`) currently:
- Uses an outdated `{Module}Interface(client)` pattern
- Has no version detection logic
- Generates a single flat method section
- Shows no distinction between V1 and V2 features
- Lacks extension library setup instructions

Discovery is currently the only versioned module. The spec defines `watched` action with `version: V2` and `entityType` parameter with `version: V2`. All other modules are V1-only.

## Goals / Non-Goals

**Goals:**
- Detect versioned modules by parsing `version` tags from OpenSpec specs (actions, parameters, types)
- Generate separate V1 and V2 sections for modules with multiple versions
- Use correct handle pattern matching the Python generator's output
- Highlight V2-only features with visual badges
- Explain V1 vs V2 handle selection in setup section
- Update main documentation index with extension library setup (NRDP, Larboard)
- Make the solution generic to automatically handle future versioned modules

**Non-Goals:**
- Modify the Python C++ header generator
- Change OpenSpec spec behavior or add new version tags
- Modify the C++ client implementation
- Support more than two versions (V3+) in this change - the pattern should be extensible but only V1/V2 is needed now
- Change the single-library build structure (firebolt-core, firebolt-extensions)

## Decisions

### 1. Reuse Python generator's version parsing logic

**Decision:** Implement version detection in the documentation generator that mirrors the Python generator's approach: parse `version` tags from actions, parameters, and types, then determine the module's max version.

**Rationale:** The Python generator already has battle-tested logic for this. Matching its approach ensures consistency between generated code and documentation. The logic is straightforward: baseline defaults to V1, check each item for `version` tag, track the maximum.

**Alternatives considered:**
- Parse generated C++ headers instead of specs - Would require header file I/O and parsing, more complex and fragile
- Hardcode Discovery as the only versioned module - Not generic, would require manual updates for each new versioned module

### 2. Separate V1 and V2 sections instead of combined view

**Decision:** For versioned modules, generate distinct "V1 Methods" and "V2 Methods" sections. V2 section includes only V2-specific features (not V1 features that V2 also has).

**Rationale:** This makes it immediately clear which features are V2-only. Users can scan the V2 section to see what's new without wading through all V1 features. The setup section will explain that V2 includes all V1 features via inheritance.

**Alternatives considered:**
- Combined view with badges on each feature - Would require badges on every method, more cluttered
- Separate pages for V1 and V2 - Would duplicate content and navigation complexity

### 3. Version badge style

**Decision:** Use a simple inline badge like `[V2 only]` next to action names, parameter names, and type names that have `version: V2`.

**Rationale:** Minimal visual overhead, easy to parse. VitePress markdown supports inline badges without custom CSS.

**Alternatives considered:**
- Callout boxes - Too heavy for inline parameter tables
- Color-coded text - Requires custom CSS, harder to maintain

### 4. Setup section structure for versioned modules

**Decision:** For versioned modules, replace the single setup block with a "Version Selection" subsection that shows both V1 and V2 handle patterns with guidance on when to use each.

**Rationale:** Users need to understand they have a choice. Showing both patterns side-by-side makes the difference obvious. The guidance helps them choose based on whether they need V2 features.

**Alternatives considered:**
- Always show V2 handle - Would break V1-only usage
- Hide V1 when V2 exists - Would be confusing for users who don't need V2 features

### 5. Extension library documentation approach

**Decision:** Add a new "Extension APIs" section to `docs/index.md` that mirrors the "Core APIs" section, with CMake linking instructions, header includes, and handle instantiation examples for NRDP and Larboard.

**Rationale:** Extensions are a separate surface with their own library (`firebolt-extensions`). Treating them as a separate section keeps the documentation organized and makes the distinction clear.

**Alternatives considered:**
- Mix extensions into the core section - Would obscure the library distinction
- Separate extension documentation page - Would fragment setup information across multiple pages

### 6. Generic handle pattern detection

**Decision:** Generate handle function names using the same logic as the Python generator: `Get{Module}Handle()` for baseline, `Get{Module}{Version}Handle()` for higher versions.

**Rationale:** This matches the actual generated code exactly. The Python generator uses this pattern at line 674 of `generate_headers.py`. Replicating it ensures documentation stays in sync.

**Alternatives considered:**
- Detect from generated headers - Would require parsing C++ headers, more complex
- Assume single version for all non-Discovery modules - Would break when new versioned modules are added

## Risks / Trade-offs

**Risk:** Version detection logic in the documentation generator may diverge from the Python generator over time.

**Mitigation:** Keep the logic simple and well-commented. Add a comment referencing the Python generator's `parse_version_tag` function. Consider extracting shared logic if divergence becomes a problem.

**Risk:** V3+ versions may require more complex documentation structure (e.g., V1, V2, V3 cumulative inheritance).

**Mitigation:** The current design is extensible. The version detection returns a max version, and the section generation can be generalized to iterate through all versions. Only V1/V2 is implemented now, but adding V3 would be straightforward.

**Trade-off:** Separate V1/V2 sections means V2 methods don't show V1 methods in their section, even though V2 includes them via inheritance.

**Mitigation:** The setup section will explain that V2 includes all V1 features. Users can look at the V1 section to see the full V2 API.

## Migration Plan

1. Update `scripts/convert-specs-to-docs.cjs` with version detection logic
2. Test on Discovery spec to verify V1/V2 sections generate correctly
3. Update `docs/index.md` with extension library setup
4. Run full documentation generation and verify all modules render correctly
5. No migration needed for users - documentation updates are transparent

## Open Questions

None - the approach is straightforward and matches existing patterns in the codebase.
