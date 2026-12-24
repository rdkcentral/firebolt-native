# Native Surface Generation Mapping

Normative mapping from `openspec/specs/api/<surface>/<module>/spec.md` YAML
frontmatter to the C++ surface. `<surface>` is `core` or `extension`; it
selects the namespace (`firebolt::<surface>::<module>`), the spec path
(`api/<surface>/<module>`), and the output paths described in §2. This
document is the authoritative field-by-field translation used by the
LLM-driven generator (`generate-module` skill). The retired Python
generator (`scripts/generate_headers.py`) produced the legacy
`FireboltModel`/`FireboltOperation<T>` API; **this document wins** over any
of its remaining output.

Read `_meta/common` first (Pimpl, doc rules, ABI). Read `patterns.md` for
shapes. This file defines *what each frontmatter field becomes*.

## 1. Frontmatter Schema

```yaml
module: Device            # PascalCase module name -> IDevice, Device, device ns
baseline: V1              # default V1; versioned revisions build on it
version: "9.0"            # informational doc version
platform: both            # native | web | both — see §3
stability: stable         # informational

shared-types-ref: ...     # n/a — shared types live in Shared.h
types:                    # module-local struct/enum declarations
  - name: HdrCapabilities
    kind: struct          # or "enum"
    version: V1           # optional; see §4
    properties: [...]     # same field shape as action params

properties:               # state getters -> Get<Name>()
  - name: hdr
    result: {type: object, properties: {...}}   # inline struct result
    # or result: {$ref: "#/types/HdrCapabilities"}
    since: "9.0.0"
    platform: native      # optional per-item override

actions:                  # commands -> <Name>()
  - name: deviceClass
    params: [...]         # optional
    result: {...} | null  # null -> FireboltOperation (no value)
    since: "9.0.0"
    version: V2           # optional; see §4

events:                   # subscriptions -> On<Name>()
  - name: onHdrChanged     # MUST start with "on"
    payload: {...}         # optional; default {type: object}
```

Field shapes inside `params`, `properties`, `payload`, and `types[].properties`:

```yaml
- name: entityId
  type: string            # or {type: array, items: ...}, or {$ref: ...}
  required: true          # default true; false -> std::optional<T>
  description: ...
  version: V2             # optional; see §4
  format: date-time       # informational (maps to std::string)
```

`result: null` or absent `type` means no return value.

## 2. Module Skeleton

Every module produces, in `firebolt::<surface>::<module_lower>`:

| Surface | Header | Implementation |
|---------|--------|----------------|
| `core` | `include/firebolt/core/<Module>.h` | `src/core/<Module>.cpp` |
| `extension` | `include/firebolt/extension/<module>/<Module>.h` | `src/extension/<module>/<Module>.cpp` |

```cpp
// include/firebolt/<surface-path>/<Module>.h
namespace firebolt { namespace <surface> { namespace <module> {

// 1. Module-local types (structs get write/read; enums get helpers)
struct <Type> { ...fields...; void write(FireboltObject&) const; void read(const FireboltObject&); };

// 2. Custom operation/subscription types for struct payloads/returns
class <Type>Operation { ...Pimpl, Get(timeout)/Then/OnError... };
class <Event>Subscription { ...Pimpl, IsValid/IsActive/Unsubscribe/OnEvent... };

// 3. Interface
class I<Module> { public: virtual ~I<Module>() = default; /* methods */ };

// 4. Implementation + handle
class <Module> : public I<Module> { public: explicit <Module>(core::FireboltClient&); private: struct Impl; std::unique_ptr<Impl> m_impl; };
<Module>& Get<Module>Handle(core::FireboltClient& client);   // or I<Module>& — match existing module
}}}
```

Versioned revisions add `I<Module>V2 : public I<Module>`,
`<Module>V2 : public <Module>, virtual I<Module>V2`, and
`Get<Module>V2Handle(client)` — see `Discovery.h` for the exemplar.

## 3. Filtering

- Module-level `platform`: process only `native` and `both`. `web` modules
  are skipped entirely for the native surface.
- Per-item `platform` (on properties/actions/events/params) overrides the
  module value with the same rule.

## 4. Versioning

- `baseline` defaults to `V1`. `version` on module is doc-only.
- An action's effective version = its own `version` tag, else the max
  `version` among its params, else baseline.
- A type's version = its own `version` tag, else baseline.
- Interfaces are **cumulative**: `I<Module>V2` includes all V1 + V2 members.
  In a V2+ interface, methods introduced at that version get a version
  suffix on the method name (`WatchedV2`).
- A versioned type name (`WatchedParamsV2`) is used only when a baseline
  (`V1`) version of the same type exists; types first introduced at V2+
  keep the base name unless a parent exists.
- Versioned param/result structs **derive** from their parent:
  `struct WatchedParamsV2 : public WatchedParams` — new fields appended.
- Params with `version` > interface version are excluded from that
  interface's signature.

## 5. Type Mapping

### Primitives (`type:`)

| Spec type | C++ type | Boundary operation/subscription |
|---|---|---|
| `bool`, `boolean` | `bool` | `BoolOperation` / `BoolSubscription` |
| `string` | `std::string` | `StringOperation` / `StringSubscription` |
| `integer`, `unsigned` | `uint64_t` | `UInt64Operation` |
| `number`, `double` | `double` | `DoubleOperation` |
| `array` | `std::vector<T>` (`items` required-ish; default `{"type":"string"}`) | element type decides op/sub |
| `object` + `properties` | named struct (see below) | custom `<Type>Operation` |
| `object` (no properties) | `FireboltObject` | `FireboltOperation` |
| `null` / `void` / absent result | — (no value) | `FireboltOperation` |

Notes:
- `IntOperation` exists in `firebolt::common` but current core code maps
  `integer` → `uint64_t`/`UInt64Operation`; do not introduce `IntOperation`
  without an explicit spec reason.
- Unknown/absent `type` falls back to `std::string` (legacy generator
  behavior — prefer fixing the spec instead).

### References

| `$ref` form | C++ type |
|---|---|
| `#/types/<Name>` (struct) | `<Name>` (PascalCase via `sanitize_identifier`) |
| `#/types/<Name>` where `kind: enum`, **result position** | `std::string` (enums cross the boundary as strings; helpers convert) |
| `#/types/<Name>` where `kind: enum`, **field/param position** | the enum type itself (e.g. `shared::AgePolicy`) |
| `shared:<Name>` | `shared::<Name>` (`firebolt::core::shared`, declared in `Shared.h`) |

### Optionality

- `required: false` → `std::optional<T>`.
- Optional fields inside params/structs are `std::optional<T>` members.
- The legacy generator emitted `= std::nullopt` parameter defaults; current
  headers pass param structs by `const&` — do not add default arguments
  unless the exemplar module does.

### Structs and param aggregates

- `types[]` entries and inline `object`+`properties` become structs with
  `write(FireboltObject&) const` / `read(const FireboltObject&)` declared
  in the header, defined in the module `.cpp`. JSON (de)serialization
  never appears in public headers beyond these two methods.
- Nested inline objects become `<Parent><Field>` nested struct names.
- **Params rule**: a single param → direct argument; multiple params →
  aggregate struct named `<Action>Params` (PascalCase action name +
  `Params`, e.g. `StartParams`, `WatchedParams`) passed as
  `const <Action>Params&`. The legacy `*Request` model names are dead.
- Enum wire values are sanitized via `sanitize_identifier`
  (`"app:adult"` → `AppAdult`, `"hdcp2.2"` → `Hdcp2_2`, leading digit →
  `_0` prefix).

## 6. Naming Rules

| Frontmatter | C++ construct | Rule |
|---|---|---|
| `properties[].name` | `Get<Name>()` | first char upper, **rest lowercased** (`dolbyAtmosExperienceAvailable` → `GetDolbyatmosexperienceavailable`) |
| `actions[].name` | `<Name>(...)` | first char upper, **rest lowercased** (`deviceClass` → `Deviceclass()`, `uptime` → `Uptime()`) |
| `events[].name` | `On<Name>(listener)` | strip leading `on`, first char upper, **rest preserved** (`onNameChanged` → `OnNameChanged`) |
| V2+ action in `I<Module>V2` | `<Name>V2(...)` | method name + version suffix |
| `types[].name` | `<Name>` struct/enum | `sanitize_identifier` (PascalCase) |
| module `Device` | ns `device`, `IDevice`, `Device`, `GetDeviceHandle` | module name lowercased for namespace |

The lowercasing is deliberate legacy behavior (matches every existing
header); do not "fix" it to camelCase — it is the published ABI.

## 7. Return-Type and Listener Selection

**Actions/properties:**

| Result shape | Return type |
|---|---|
| `null`/void | `FireboltOperation` |
| primitive | matching common op (`BoolOperation`, `StringOperation`, `DoubleOperation`, `UInt64Operation`) |
| enum `$ref` | `StringOperation` (boundary string) |
| struct `$ref` / inline object | custom `<Type>Operation` (Pimpl'd, in module header) |
| `shared:` struct | `shared::<Type>` inside custom op if needed |

**Events:**

```cpp
virtual <SubType> On<Event>(std::function<void(const <Payload>&, bool cancelled)> listener) = 0;
```

| Payload shape | Subscription type |
|---|---|
| `bool` | `BoolSubscription` |
| `string` | `StringSubscription` |
| `integer`/`unsigned` | `UInt64Subscription` |
| `number`/`double` | (no common double sub today — use typed wrapper or escalate) |
| `array` of primitives | `StringArraySubscription` for string arrays; else typed wrapper |
| struct / inline object | typed `<Payload>Subscription` wrapper (Pimpl'd) |

The `bool` listener arg is the cancellation flag. Typed wrappers expose
`IsValid()`, `IsActive()`, `Unsubscribe()`, `OnEvent(cb)` and parse the
JSON payload via `FireboltObject` + the struct's `read()`.

## 8. Wire Names and Implementation

- Method wire name: `<module_lower>.<action name>` exactly as in
  frontmatter (`device.deviceClass`, `accessibility.closedCaptionsSettings`).
- Event wire name: `<module_lower>.on<Event>` (`device.onHdrChanged`).
- `Impl` holds `core::FireboltClient*` (pointer, not reference); methods
  call `client->Send(method, paramsJson)` / subscribe equivalents and wrap
  the result in the operation/subscription type.
- JSON-RPC `error` field is checked inside operation `Impl`s before
  parsing payloads.

## 9. Documentation Rules

- Every public type/method gets `@brief`; params `@param`; returns
  `@retval`/`@return`; `@since` from the frontmatter `since` field
  (ABI-12/13 in `_meta/common/ABI.md`).
- Constraints (`minimum`, `maximum`, `minLength`, `maxLength`, `pattern`)
  MAY be recorded as comments; they are not enforced at the boundary.

## 10. Legacy Generator Divergences (do NOT replicate)

The retired Python header generator's output differed from current
conventions. Current headers + this document are authoritative:

| Python generated | Current convention |
|---|---|
| `FireboltModel<T>` CRTP structs | plain structs + `write`/`read` |
| `FireboltOperation<T>` template returns | `firebolt::common` op types / `FireboltOperation` |
| `<Action>Request` param models | `<Action>Params` aggregates |
| raw `FireboltSubscription` returns | typed/common subscription wrappers |
| `Get<Prop>` for everything | `Get<>` only for `properties:`; actions bare |
| method names camelCase | first-upper-rest-lower (see §6) |
| automatic `SO_VERSION` bump | manual, reviewed per release |

The Python generator remains useful ONLY as the reference for frontmatter
parsing semantics (version tags, platform filtering, `$ref` resolution,
`sanitize_identifier`) — which this document has absorbed.
