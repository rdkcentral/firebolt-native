# Tasks

## 1. Version Detection Logic

- [x] 1.1 Add function to parse version tags from actions in convert-specs-to-docs.cjs and verify it extracts version: V2 when present
- [x] 1.2 Add function to parse version tags from parameters in convert-specs-to-docs.cjs and verify it extracts version: V2 when present
- [x] 1.3 Add function to parse version tags from types in convert-specs-to-docs.cjs and verify it extracts version: V2 when present
- [x] 1.4 Add logic to determine module's max version by checking all actions, parameters, and types in convert-specs-to-docs.cjs and verify Discovery is detected as V2 while Device remains V1

## 2. Handle Pattern Generation

- [x] 2.1 Modify setup section generation to use Get{Module}Handle() pattern for baseline versions in convert-specs-to-docs.cjs and verify Device.md shows GetDeviceHandle()
- [x] 2.2 Add logic to generate Get{Module}V2Handle() for V2 modules in convert-specs-to-docs.cjs and verify Discovery.md shows GetDiscoveryV2Handle()
- [x] 2.3 Remove the outdated {Module}Interface(client) pattern from convert-specs-to-docs.cjs and verify no module documentation uses this pattern

## 3. V1/V2 Section Generation

- [x] 3.1 Add logic to detect if module has multiple versions (max version > baseline) in convert-specs-to-docs.cjs and verify Discovery is flagged as versioned
- [x] 3.2 Add logic to generate separate "V1 Methods" section for versioned modules in convert-specs-to-docs.cjs and verify Discovery.md has V1 Methods section
- [x] 3.3 Add logic to generate separate "V2 Methods" section for versioned modules in convert-specs-to-docs.cjs and verify Discovery.md has V2 Methods section
- [x] 3.4 Implement filtering to include only baseline actions/properties in V1 section in convert-specs-to-docs.cjs and verify Discovery V1 section excludes watched
- [x] 3.5 Implement filtering to include only V2-specific actions/properties in V2 section in convert-specs-to-docs.cjs and verify Discovery V2 section includes watched

## 4. Version Badges

- [x] 4.1 Add logic to append `[V2 only]` badge to action names with version: V2 in convert-specs-to-docs.cjs and verify Discovery watched shows badge
- [x] 4.2 Add logic to append `[V2 only]` badge to parameter names with version: V2 in convert-specs-to-docs.cjs and verify Discovery watched entityType shows badge
- [x] 4.3 Add logic to append `[V2 only]` badge to type names with version: V2 in convert-specs-to-docs.cjs and verify Discovery EntityType shows badge

## 5. Setup Section Updates

- [x] 5.1 Add "Version Selection" subsection to setup for versioned modules in convert-specs-to-docs.cjs and verify Discovery.md shows version selection guidance
- [x] 5.2 Generate V1 handle instantiation code block in version selection subsection in convert-specs-to-docs.cjs and verify Discovery.md shows GetDiscoveryHandle() example
- [x] 5.3 Generate V2 handle instantiation code block in version selection subsection in convert-specs-to-docs.cjs and verify Discovery.md shows GetDiscoveryV2Handle() example
- [x] 5.4 Add explanatory text about when to use V1 vs V2 in version selection subsection in convert-specs-to-docs.cjs and verify guidance is clear and actionable

## 6. Extension Library Documentation

- [x] 6.1 Add "Extension APIs" section to docs/index.md after "Core APIs" section and verify section appears in the documentation
- [x] 6.2 Add CMake linking instructions for firebolt-extensions library in docs/index.md and verify the library path is correct
- [x] 6.3 Add header include examples for NRDP and Larboard in docs/index.md and verify include paths match actual file locations
- [x] 6.4 Add handle instantiation examples for NRDP and Larboard in docs/index.md and verify GetNRDPHandle() and GetLarboardHandle() patterns are shown
- [x] 6.5 Update the "Modules" list in docs/index.md to include extension modules and verify NRDP and Larboard are listed

## 7. Testing and Verification

- [x] 7.1 Run documentation generation on all core modules and verify all module pages render correctly
- [x] 7.2 Run documentation generation on extension modules and verify NRDP and Larboard pages render correctly
- [x] 7.3 Verify Discovery.md shows correct V1/V2 structure by inspecting the generated markdown
- [x] 7.4 Verify Device.md (single version) shows unchanged structure by inspecting the generated markdown
- [x] 7.5 Verify docs/index.md includes extension setup information by inspecting the generated markdown
- [x] 7.6 Run `npm run docs:dev` locally and verify all documentation pages load without errors
- [x] 7.7 Navigate to Discovery page in local dev server and verify V1/V2 sections display correctly
- [x] 7.8 Navigate to docs/index.md in local dev server and verify extension setup section displays correctly
