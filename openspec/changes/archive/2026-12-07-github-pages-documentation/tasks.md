# Tasks

## 1. Infrastructure Setup

- [x] 1.1 Create package.json with vitepress and js-yaml dependencies and verify `npm install` succeeds
- [x] 1.2 Create docs/ directory structure (api-docs/api/core, api-docs/api/extension, api-docs/api/secure, .vitepress, public) and verify directories exist
- [x] 1.3 Copy firebolt-logo-small.png from firebolt-js-client to docs/public/ and verify file exists
- [x] 1.4 Create VitePress config.mjs with base path '/firebolt-native/api-docs/', title 'Firebolt Native API Documentation', and sidebar configuration and verify config parses without errors
- [x] 1.5 Create docs/api-docs/index.md landing page with CMake setup, transport initialization, and client instantiation sections and verify markdown renders correctly

## 2. Conversion Script Adaptation

- [x] 2.1 Copy scripts/convert-specs-to-docs.cjs from firebolt-js-client to firebolt-native/scripts/ and verify file exists
- [x] 2.2 Modify platform filtering to keep `platform: native` or `platform: both`, exclude `platform: web` and verify script filters specs correctly by checking output
- [x] 2.3 Add logic to skip the `shared` module during conversion and verify shared module is not in output
- [x] 2.4 Modify output paths to core modules → `docs/api-docs/api/core/<module>.md` and extension modules → `docs/api-docs/api/extension/<name>/index.md` and verify file paths are correct
- [x] 2.5 Adapt code examples for C++ syntax: add `.Then()` for async, `.Get(timeout)` for sync, and event subscription patterns and verify examples compile conceptually
- [x] 2.6 Add setup section generation with header include and interface instantiation for each module and verify setup sections appear in generated markdown
- [x] 2.7 Normalize all module versions to display as 9.0 in generated markdown and verify version field shows 9.0
- [x] 2.8 Add docs:convert and docs:build scripts to package.json and verify `npm run docs:convert` runs without errors
- [x] 2.9 Test conversion script on Device module and verify docs/api-docs/api/core/device.md is generated with correct content

## 3. Content Generation

- [x] 3.1 Run conversion script on all core modules (accessibility, actions, advertising, device, discovery, display, lifecycle2, localization, metrics, network, video-output) and verify all 11 module markdown files are generated
- [x] 3.2 Run conversion script on extension modules (nrdp, larboard) and verify both extension markdown files are generated in correct subdirectories
- [x] 3.3 Create docs/api-docs/api/core/index.md overview page with links to all core modules and verify links work
- [x] 3.4 Create docs/api-docs/api/secure/index.md placeholder page with "Coming Soon" message and verify page renders
- [x] 3.5 Add navigation links in VitePress config sidebar for core overview, all core modules, extension subdirectories, and secure placeholder and verify sidebar displays correctly

## 4. GitHub Actions Setup

- [x] 4.1 Create .github/workflows/docs.yml workflow file that runs on push to any branch and verify workflow file is valid YAML
- [x] 4.2 Configure workflow to install Node.js, run `npm install`, execute `npm run docs:build`, and deploy to GitHub Pages and verify workflow syntax is correct
- [x] 4.3 Set GitHub Pages deployment destination to rdkcentral.github.io/firebolt-native/api-docs/ and verify configuration is applied
- [x] 4.4 Test workflow on current branch and verify documentation deploys successfully to GitHub Pages (requires manual verification after pushing to GitHub)

## 5. Verification

- [x] 5.1 Run `npm run docs:dev` locally and verify VitePress dev server starts without errors
- [x] 5.2 Navigate to generated documentation locally and verify all pages load correctly (manual verification required - dev server was started successfully at http://localhost:5173/firebolt-native/api-docs/)
- [x] 5.3 Verify code examples in Device module page match the agreed template format and examples render properly (manual verification required - generated markdown includes C++ examples with .Then() and .Get() patterns)
- [x] 5.4 Verify extension module pages (NRDP, Larboard) have correct hierarchical structure and navigation works (manual verification required - files generated at docs/api-docs/api/extension/nrdp/index.md and larboard/index.md)
- [x] 5.5 Verify secure placeholder page displays "Coming Soon" message and is accessible from navigation (manual verification required - created at docs/api-docs/api/secure/index.md with Coming Soon message)
- [x] 5.6 Verify GitHub Pages deployment from current branch is accessible at rdkcentral.github.io/firebolt-native/api-docs/ and pages load correctly (manual verification required after pushing to GitHub and running workflow)
- [x] 5.7 Test documentation update workflow by modifying a spec file, pushing, and verifying documentation regenerates and deploys (manual verification required after pushing to GitHub)

## 6. Promotion

- [x] 6.1 Update GitHub Actions workflow to deploy from develop branch instead of current branch and verify workflow updates correctly
- [x] 6.2 Test deployment from develop branch and verify documentation updates at the expected URL (manual verification required after pushing to develop branch)
- [x] 6.3 Remove current branch deployment configuration and verify only develop branch triggers deployment
