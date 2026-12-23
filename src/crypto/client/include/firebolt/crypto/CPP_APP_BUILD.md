# Caller Build Rules — firebolt-crypto-client

**Status:** Adopted for `firebolt-crypto-client` 0.1.0.
**Spec:** [`C++ABI.md`](C++ABI.md) section 5 (rules ABI-CPP25 through ABI-CPP30).

These are the build settings a caller MUST use when compiling against the
`firebolt/crypto` public headers. The boundary contains standard-library
types (`std::string`, `std::vector`, `std::optional`, `std::function`,
`std::shared_ptr`), so the rules in `C++ABI.md` section 4 apply in full.

## Platform values

| Setting | Required value |
|---|---|
| Compiler family | GCC or Clang (Itanium C++ ABI). MSVC is not supported by this release. |
| Language standard | C++17 or later, same major toolchain generation as the delivered library. |
| Standard library | libstdc++ (GCC) or libc++ (Clang). Caller and library MUST use the same standard library. |
| `_GLIBCXX_USE_CXX11_ABI` | `1` (the default). The library is built with the C++11 ABI. |
| `-fabi-version` | Compatible with the library build (GCC default for the toolchain major version). |
| RTTI | MUST be enabled. Do NOT use `-fno-rtti`; the revision mechanism relies on `dynamic_cast`. |
| Enum size | Default. Do NOT use `-fshort-enums`. All public enums are `enum class : int32_t`. |
| Structure packing | Default. Do NOT use `#pragma pack` or `-fpack-struct` on public types. |
| Symbol visibility | The headers mark public types `visibility("default")` via `FIREBOLT_CRYPTO_API`, so callers MAY use `-fvisibility=hidden`. |
| `dlopen()` flags (if used) | Consistent flags for the process; record the header release compiled against. |

## Enforcement

These rules are **documented, not machine-checked** in the caller's build
environment (open point OP2 in `ABI.md`). Release validation relies on:

1. `abidiff` between releases of the public headers/library (ABI-17 gate 1).
2. Building the previous release's callers against the new headers
   (ABI-17 gate 2).
3. Running old caller binaries against the new implementation
   (ABI-17 gate 3).

A caller that cannot meet these settings MUST NOT link against
`firebolt-crypto-client`; use the C wire protocol or rebuild from source
instead.
