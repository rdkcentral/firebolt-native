# Tasks

## 1. Prerequisites

- [ ] 1.1 Confirm `meta-specs` change is applied (`_meta/common`, `_meta/core` specs exist under `openspec/specs/_meta/`); verify with `openspec list --specs`
- [ ] 1.2 Confirm `pimpl-binary-compatibility` remaining work needed by this change is merged (Pimpl'd `FireboltClient`, common operation/subscription types, converted module interfaces); verify `ninja firebolt-core` builds in Docker

## 2. Unified Client — Buffer Transport Support

- [ ] 2.1 Add `FireboltClient(std::shared_ptr<IFireboltBufferTransport>)` constructor declaration to `include/firebolt/core/FireboltClient.h` and Impl support in `src/core/FireboltClient.cpp`; verify header compiles standalone
- [ ] 2.2 Relocate envelope wrap/unwrap logic from `src/secure/core/client/` into `FireboltClient::Impl` (private codec, not in public headers); verify unit-testable via mock buffer transport
- [ ] 2.3 Unify message routing: buffer-path incoming messages are unwrapped to JSON-RPC strings then flow through the existing `OnTransportMessage` routing; verify response correlation, subscription ACK/cancel, and event routing behave identically for both transports via mock-transport tests
- [ ] 2.4 Ensure `Send`/`Subscribe` signatures and behavior are transport-agnostic; verify no transport type leaks into module-facing API
- [ ] 2.5 Increment `src/core/SO_VERSION` (ABI-breaking constructor/API change) and verify CMake picks it up; verify `ninja firebolt-core` builds in Docker

## 3. Secure Surface Removal

- [ ] 3.1 Migrate `include/firebolt/secure/core/Lifecycle.h` consumers/tests to `firebolt/core/Lifecycle.h` with a buffer-backed `FireboltClient`; verify secure Lifecycle tests pass or are ported
- [ ] 3.2 Delete `include/firebolt/secure/`, `src/secure/core/client/`, and secure-client CMake targets; verify no references remain (`grep -r "FireboltSecureClient\|firebolt/secure"` returns only spec/docs)
- [ ] 3.3 Relocate or delete `EnvelopeWrapper` sources (logic now inside client Impl); verify `ninja` full build succeeds in Docker including tests
- [ ] 3.4 Update `api-header-client`-related docs/READMEs that reference the secure path; verify documentation builds or renders

## 4. Generation Workflow — Pilot

- [ ] 4.1 Write the spec-coverage verifier script (parse spec frontmatter; assert every action/property/event/type appears in generated header/cpp); verify it reports correctly against an existing module and against a deliberately broken copy
- [ ] 4.2 Author the generation skill/workflow doc (`.devin/skills/` or `scripts/`) describing inputs: spec frontmatter + `_meta/common` + `_meta/core` + exemplar module; verify a dry-run walkthrough on paper for one module
- [ ] 4.3 Pilot: generate `Accessibility` module artifacts via the new workflow into a scratch dir; run coverage verifier + Docker build; verify output matches or improves on current hand-written files
- [ ] 4.4 Resolve pilot diffs — adopt generated output where correct, fix workflow where it deviates; verify `ninja firebolt-core` still builds

## 5. Generation Rollout

- [ ] 5.1 Generate/verify remaining core modules one at a time (Device, Discovery, Lifecycle, etc.), running coverage verifier + build per module; verify each module's tests still pass
- [ ] 5.2 Generate unit tests per module per `_meta/common` testing baseline (mock transport, sync/async/error/unsubscribe paths); verify tests compile and pass in Docker
- [ ] 5.3 Decide fate of `scripts/generate_headers.py`: retire, reduce to coverage-verifier role, or keep as reference; verify CMake `generate-headers` target reflects the decision
- [ ] 5.4 Run full test suite and release build in Docker; verify all green

## 6. Documentation

- [ ] 6.1 Update build/distribution docs for unified client (single constructor pair, secure transport usage) and the new generation workflow; verify docs render
- [ ] 6.2 Document SO_VERSION implications of the constructor addition; verify doc accuracy against `src/core/SO_VERSION`
- [ ] 6.3 Author the core ABI policy file (`LOCAL_ABI.md` or `CPP_APP_BUILD.md` equivalent) recording caller build rules for `std::` types in the boundary — compiler family (GCC/Clang, Itanium ABI), same standard library (libstdc++/libc++), `_GLIBCXX_USE_CXX11_ABI=1`, RTTI required, no `-fshort-enums`/layout-changing flags, compatibility window, and interface inventory; modeled on `src/crypto/client/include/firebolt/crypto/CPP_APP_BUILD.md`; verify it satisfies the `_meta/common` Project ABI Policy File requirement and is referenced from `_meta/core` docs

## Workflow follow-up

- Archive `unified-client-llm-generation` after tasks complete and specs sync; archive `meta-specs` and close out `pimpl-binary-compatibility` section 9 per its handoff tasks.
