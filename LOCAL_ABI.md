# ABI Policy — firebolt-core / firebolt-common

This file is the ABI policy file required by `_meta/common` ("Project ABI Policy
File"). It records the open project choices for the core client surface:
compatibility window, caller build rules, interface inventory, tool settings,
and waivers. Cross-language classification lives in
`openspec/specs/_meta/common/ABI.md`; C++-specific rules live in
`openspec/specs/_meta/common/C++ABI.md` (rule identifiers ABI-CPP*).

## Scope

Applies to the shared library built from this repository:

- `libfirebolt-core` — `FireboltClient`, module interfaces, and module
  implementations under `include/firebolt/core/` and `include/firebolt/`
  transport interfaces

`src/common` is built as a **static** library and folded into
`libfirebolt-core`: only the core surface consumes these types, so there is no
separate deployed artifact or soname for it. Its symbols are exported through
`libfirebolt-core` and are covered by this policy. Public common headers
(operation/subscription types, `FireboltObject`, state interfaces) live under
`include/firebolt/common/`; internal helpers (`detail/`, `Logging`, `Utils`,
`EventRegistry`, `OperationState`, `StateFactory`) live under
`src/common/include/firebolt/common/` and are not part of the supported
interface.

Extension modules (NRDP, Larboard) are separate shared libraries
(`libfirebolt-nrdp`, `libfirebolt-larboard`) built from
`src/extension/<module>/` with their own per-module `SO_VERSION`. They link
`firebolt-core`/`firebolt-common` and consume `FireboltClient` like any other
caller; their public headers live under `include/firebolt/extension/<module>/`.
Each extension library's ABI is governed by its own `SO_VERSION` under the
same compatibility-window rules below.

## Compatibility window

- `SO_VERSION` (`src/core/SO_VERSION`, currently `5`) is the compatibility
  token. Any change to a published header under `include/firebolt/` that alters
  the compiled interface is ABI-breaking and MUST increment `SO_VERSION`.
- A caller built against `SO_VERSION` N MUST be supported for the two most
  recent released `SO_VERSION` values (window = current + previous minor
  line). Breaking changes land only on a new `SO_VERSION`; the previous
  `SO_VERSION` library remains installable side-by-side via the
  `libfirebolt-core.so.<N>` soname symlink.
- Deprecation: a public item scheduled for removal SHALL be marked deprecated
  for at least one full `SO_VERSION` cycle before removal.

## Caller build rules

The public boundary contains standard-library types (`std::string`,
`std::vector`, `std::optional`, `std::function`, `std::shared_ptr`,
`std::chrono::milliseconds`), so the `_meta/common/C++ABI.md` section 4 rules
apply in full. Modeled on
`src/crypto/client/include/firebolt/crypto/CPP_APP_BUILD.md`.

| Setting | Required value |
|---|---|
| Compiler family | GCC or Clang (Itanium C++ ABI). MSVC is not supported. |
| Language standard | C++17 or later, same major toolchain generation as the delivered library. |
| Standard library | libstdc++ (GCC) or libc++ (Clang). Caller and library MUST use the same standard library. |
| `_GLIBCXX_USE_CXX11_ABI` | `1` (the default). |
| RTTI | MUST be enabled. Do NOT use `-fno-rtti`. |
| Enum size | Default. Do NOT use `-fshort-enums`. Public enums are `enum class` with fixed underlying type. |
| Structure packing | Default. Do NOT use `#pragma pack` or `-fpack-struct` on public types. |
| `dlopen()` flags (if used) | Consistent flags for the process; record the header release compiled against. |

## Interface inventory

Public, ABI-relevant entry points (all Pimpl'd per `_meta/common`):

- `firebolt::core::FireboltClient` — constructors taking
  `std::shared_ptr<IFireboltTextTransport>` or
  `std::shared_ptr<IFireboltBufferTransport>`; `Send`, `Subscribe`,
  `SendUnsubscribeRequest`.
- `firebolt::core::<Module>` / `I<Module>` — one interface + implementation
  pair per spec module under `include/firebolt/core/` (Accessibility, Actions,
  Advertising, AppSession, Audio, AudioOutput, Device, Discovery, Display,
  Lifecycle, Lifecycle2, Localization, Metrics, Network, Presentation,
  SpeechSynthesis, Stats, TextToSpeech, VideoOutput, Window).
- `firebolt::core::<Module>::Get*Handle(FireboltClient&)` — module accessor
  functions.
- `firebolt::common::*Operation` / `*Subscription` — typed operation and
  subscription wrappers (Bool, String, Int, Double, UInt64, StringArray, plus
  per-module typed variants).
- `firebolt::IFireboltTextTransport`, `firebolt::IFireboltBufferTransport` —
  transport interfaces injected by the caller.

## Tool settings

- ABI verification gate: `abidiff` between releases of the public
  headers/library (ABI-17 gate 1), previous-release callers rebuilt against new
  headers (gate 2), and old caller binaries run against the new implementation
  (gate 3). These are documented, not machine-checked in the caller's build
  environment (open point OP2 in `_meta/common/ABI.md`).
- `SO_VERSION` bump is enforced by review; `src/core/SO_VERSION` feeds
  `VERSION`/`SOVERSION` in `src/core/CMakeLists.txt`.

## Waivers

None.
