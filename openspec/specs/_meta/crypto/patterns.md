# Pimpl Pattern — see `_meta/common`

The Pimpl / ABI-stability standard is now owned by `_meta/common`
(`openspec/specs/_meta/common/spec.md` → *Pimpl Pattern for ABI Stability*,
with reference code in `_meta/common/patterns.md` and review items in
`_meta/common/CHECKLIST.md`). It applies identically to crypto.

## Crypto-specific application notes

- Public headers live flat under `include/firebolt/crypto/`:
  `CryptoClient.h`, `IFireboltCrypto.h`, `Types.h`, `Errors.h`,
  `CryptoOperation.h`, `SharedBuffer.h`.
- `CryptoClient` hides its implementation behind `class Impl;` +
  `std::unique_ptr<Impl>`; the `Impl` definition lives in a private header
  under `src/crypto/client/src/` (e.g., `OperationImpl.h`, `Adapter.h`),
  which is never installed publicly.
- `SharedBuffer` manages an fd/mapping/ids triple — all hidden behind its
  own Pimpl `Impl` (see `shared-buffer.md`).
- Crypto deliberately does NOT depend on firebolt-common; its minimal async
  abstraction is its own (see `operations.md`).
