# Native Surface Pattern Reference

Reference implementations for `_meta/core` requirements. Exemplars are the
hand-written modules in `include/firebolt/core/` + `src/core/` — prefer them
over this document when they disagree (this doc summarizes; code is truth).

These patterns apply identically to both native surfaces. For `extension`
modules (`firebolt::extension::<module>`), substitute the paths: headers at
`include/firebolt/extension/<module>/<Module>.h`, implementation at
`src/extension/<module>/<Module>.cpp`, and `Get<Module>Handle` delegates to
`client.GetInterface` like every other module. Current extension exemplars:
`include/firebolt/extension/nrdp/NRDP.h` + `src/extension/nrdp/NRDP.cpp`
(struct ops/subs) and `include/firebolt/extension/larboard/Larboard.h` +
`src/extension/larboard/Larboard.cpp` (primitive op only).

## Module Structure

```cpp
// include/firebolt/core/Device.h (abridged)
namespace firebolt { namespace core { namespace device {

struct HdrCapabilities { bool hdr10; /* ... */
    void write(FireboltObject&) const;
    void read(const FireboltObject&); };

class HdrCapabilitiesOperation {           // custom op for struct return
public:
    explicit HdrCapabilitiesOperation(FireboltOperation op);
    HdrCapabilities Get(std::chrono::milliseconds timeout = /*...*/);
    void Then(std::function<void(const HdrCapabilities&)> cb);
    void OnError(std::function<void(const std::string&)> cb);
private:
    struct Impl; std::unique_ptr<Impl> m_impl;
};

class IDevice { /* virtual FireboltOperation/StringOperation/... methods */ };

class Device : public IDevice {
public:
    explicit Device(core::FireboltClient& client);
    // overrides...
private:
    struct Impl; std::unique_ptr<Impl> m_impl;   // Impl holds FireboltClient*
};

IDevice& GetDeviceHandle(core::FireboltClient& client);
}}}
```

```cpp
// src/core/Device.cpp (abridged)
struct Device::Impl { core::FireboltClient* client; };
HdrCapabilitiesOperation Device::GetHdr() {
    return HdrCapabilitiesOperation(m_impl->client->Send("device.hdr", "{}"));
}
```

Rules: pointer (not reference) to client inside `Impl`; wire names match spec
frontmatter (`device.hdr`, `device.onHdrChanged`).

## Common Operation Types

Primitive returns reuse `firebolt::common` operations:

```cpp
BoolOperation     GetDolbyatmosexperienceavailable();
StringOperation   GetName();
DoubleOperation   Uptime();
UInt64Operation   Timeinactivestate();
```

Headers: `include/firebolt/common/operations/*.h`; impls in
`src/common/operations/`. Consumers call `Get(timeout)` (sync) or
`Then(cb)` + `OnError(cb)` (async).

## Custom Operation Types

Module-struct returns get a dedicated Pimpl'd operation in the module header
(see `HdrCapabilitiesOperation` above, `ClosedCaptionsSettingsOperation` in
`Accessibility.h`). The `.cpp` `Impl` holds the `FireboltOperation`, parses
the JSON-RPC string response via `FireboltObject`, checks for an `error`
field before returning the typed value.

## Subscription Wrappers

Primitive payloads → common subscriptions (`BoolSubscription`,
`StringSubscription`, `UInt64Subscription`, `StringArraySubscription`).

Struct payloads → typed wrapper declared in the module header:

```cpp
class HdrCapabilitiesSubscription {           // in Device.h
public:
    explicit HdrCapabilitiesSubscription(FireboltSubscription sub);
    bool IsValid() const; bool IsActive() const; bool Unsubscribe();
    void OnEvent(std::function<void(const HdrCapabilities&, bool)> cb);
private:
    struct Impl; std::unique_ptr<Impl> m_impl;
};
```

`Impl` holds the `FireboltSubscription`, the typed `eventCallback`, and a
`parseX(json)` helper using `FireboltObject` + the struct's `read()`.

## Wire Name Convention

| Spec frontmatter | C++ method | JSON-RPC strings |
|---|---|---|
| action `hdr` in module `device` | `GetHdr()` | `"device.hdr"` |
| event `onHdrChanged` | `OnHdrChanged(...)` | `"device.onHdrChanged"` |
| property `name` | `GetName()` / `Name()` | `"device.name"` |

Names are derived from frontmatter; when hand-editing, keep them identical.
