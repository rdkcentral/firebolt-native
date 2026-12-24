# ABI Rules for Public Interfaces

**Status:** Draft for agreement. The rules are not yet adopted.
**Version:** 0.2
**Applies to:** every public interface that one separately built binary uses to call another: C and C++ headers, and protobuf wire definitions.
**Language rules:** [`C_ABI.md`](C_ABI.md), [`CPP_ABI.md`](CPP_ABI.md). **Wire rules:** [`PROTO_WIRE.md`](PROTO_WIRE.md).
**Tools:** [`abitest/`](../working/abitest/README.md).

The key words MUST, MUST NOT, SHOULD, SHOULD NOT and MAY have the meaning in RFC 2119. Each rule has a stable identifier, so reviews and checklists can cite it.

---

## 1. Purpose and scope

### 1.1 Purpose

This document defines the rules that keep a public interface binary compatible when it changes. A reviewer uses the rules to test a proposed interface, or a proposed change to an interface, before it is accepted.

The rules do not depend on one product. A project records its own choices in a `LOCAL_ABI.md` file next to its headers (see section 8).

### 1.2 Scope

- **In scope.** A public header (C or C++) that a caller compiles into its own binary, and a protobuf definition that two binaries exchange.
- **Out of scope.** Source-only libraries that the caller always rebuilds. Private headers. Behavior that is not visible in a declaration (the behavior rules in section 5 cover the visible part).

### 1.3 Terms

| Term | Meaning |
|---|---|
| API | The declarations that a caller uses at compile time. |
| ABI | The binary form of the API: symbol names, object layout, vtable layout, calling convention and type representation. |
| Caller | The binary that uses an interface. |
| Implementation | The binary that provides an interface. |
| Published interface | An interface in a released set of headers. |
| Revision | A new interface that extends a published interface and keeps it unchanged. |
| Boundary | The point where two separately built binaries meet. |
| Window | The number of releases for which an old caller MUST keep working. |

### 1.4 Why the rules exist

A caller compiles the public headers into its own objects. The caller then depends on the binary form of those headers: offsets of data members, sizes of objects, numbers of vtable slots, names of symbols and the representation of types. The implementation can be replaced later without a rebuild of the caller. If a header change alters any of those facts, the old caller calls the wrong function or reads the wrong memory. The compiler and the linker report no error.

---

## 2. Compatibility contract

- **ABI-1.** A caller that is built against release N of an interface MUST keep working when the implementation is updated to release N+k, for every k inside the window (rule ABI-6).
- **ABI-2.** The implementation MUST NOT call a function, or send a value, that the caller does not know about (rule ABI-5 covers the exception that the caller opts in to).
- **ABI-3.** A caller that is built against newer headers MUST check that a newer operation exists before it calls the operation. A caller that uses only older operations MUST work with an older implementation.
- **ABI-4.** A newer implementation with an older peer in the other direction (for example a newer client library with an older server) is not supported, unless a document states that it is.
- **ABI-5.** A new feature MUST be unavailable to a caller until the caller is rebuilt and, where a rule requires it, opts in.
- **ABI-6.** The window is two major versions: a release of major version N supports callers that were built against major version N or N-1. This is an assumption. See open point OP1.

A release that cannot keep these rules is an ABI-incompatible release. Its release notes MUST say so. Callers rebuild against its headers, and the caller, headers and implementation come from the same release.

---

## 3. Classification of changes

| Class | Examples | Required action |
|---|---|---|
| Additive, no impact on old callers | A new `optional` protobuf field with a safe default. A new exported function in a new symbol version. A new interface revision that the old caller never meets. | Release notes. |
| New revision | A new callback for a caller-implemented interface. A new function for an implementation-provided interface. A new parameter for an existing function. | A new interface (revision) under the language rules. A compatibility test. |
| Visible behavior change | A new enum value that a caller can receive. A different result for an existing call. | An opt-in, or a mapping to a value that the earlier release delivered (rule ABI-8). |
| Breaking | Removing or changing a published declaration. Changing the size of an object that the caller allocates. | Removal only after deprecation (rules ABI-10 and ABI-11). Agreement of the owners of the interface. |

- **ABI-7.** A change MUST be classified with the table before review. A reviewer MUST reject a change that is classified as additive but is not.
- **ABI-8.** A new enum value that a caller can receive MUST be sent only to a caller that opted in. For other callers, the implementation MUST map the value to a value that the earlier release delivered.
- **ABI-9.** The meaning of an existing enum value, return code or field MUST NOT change.

---

## 4. Deprecation and removal

- **ABI-10.** A deprecated item MUST stay working in every release of the same major version. The header and the release notes MUST mark it.
- **ABI-11.** An item that is deprecated in major version M MUST keep working in major versions M and M+1. It MAY be removed in major version M+2. This follows from the window (rule ABI-6).

---

## 5. Documentation rules for public headers

These rules apply to C and C++ headers.

- **ABI-12.** Each new interface (class), struct and enum MUST have a doxygen comment with `@brief` and `@since` (the release that added it). The functions, members and enum values of a new interface or type inherit the `@since`. An enum value or struct member that is added to an existing type MUST have its own `@since`. A reviewer flags a missing tag as an error.
- **ABI-13.** Each new function MUST have a doxygen comment with `@brief`, one `@param` for each parameter, and one `@retval` for each return value. When the return value is not a fixed code or status, `@return` replaces `@retval`.
- **ABI-14.** A new function that the caller calls MUST report failure through its return value. It MUST NOT return `void`. A callback MAY return `void`.
- **ABI-15.** A parameter or member with a closed set of values MUST use an enum. A parameter with an open set of values MAY use a string. A new enum value follows rule ABI-8.
- **ABI-16.** A new callback MUST have a default (empty or documented) body, so that a caller that does not implement it still compiles. A callback MUST NOT be pure unless it replaces a function that the caller already had to implement.

---

## 6. Review and verification

### 6.1 Reviewer checklist

A reviewer asks these questions for every change to a public interface. A review comment MUST name the rule identifier that the change violates.

1. Is the change classified with section 3? (ABI-7)
2. Does the change alter a published declaration, a vtable, a struct or an exported symbol? (language documents)
3. Does the change alter the size or layout of an object that the caller allocates? (ABI-CPP4, ABI-C8, ABI-C9)
4. Does the change add an enum value that a caller can receive? (ABI-8)
5. Does the change send an event, a value or a field that an older peer cannot handle? (PW9, PW10)
6. Does each new interface, struct and enum have `@since`, and does each new function have the tags that ABI-13 requires? (ABI-12, ABI-13)
7. Does each new function report failure through its return value, and does each new callback have a default body? (ABI-14, ABI-16)
8. Is every new finding of the static audit explained or waived? (rule ABI-18)
9. Did the author add the compatibility test that section 6.2 requires? (ABI-17)

### 6.2 Verification gates

- **ABI-17.** A change to a public interface SHOULD pass these checks in continuous integration:
  1. **Layout comparison.** Run `abidiff` (or an equivalent tool) between the headers or binaries of the last release and the changed ones. A reviewer checks every incompatible result. An incompatible result for a published interface is a defect.
  2. **Old caller build.** Build the last released callers against the changed headers. The build MUST succeed with no source change, unless the release is declared ABI incompatible.
  3. **Old caller run.** Run the old caller binary against the new implementation. Include a test that calls each function and each callback of every published interface.
  4. **Old peer with new peer.** For a wire interface, run the component tests of the last released client against the new server (see `PROTO_WIRE.md`).
  5. **Type information.** For C++ revisions, test that the implementation finds a new revision in an object that a separate shared object defines, and that it does not find it in an object that implements only the older interface.
- **ABI-18.** The static design audit (`abitest/cpp_abi_audit.py` for C++) SHOULD run on the changed headers. The author MUST explain each new finding or record a waiver with a reason. A finding is a review indicator and is not proof of incompatibility.

The tools, their limits and how to run them are in [`abitest/README.md`](../working/abitest/README.md).

---

## 7. Design practice for new interfaces

An interface that is designed with ABI in mind needs fewer revisions. A designer SHOULD:

1. Keep the boundary small. A small, stable core interface changes less than a large one.
2. Hide the object. Give the caller an opaque handle (C) or a pure interface and a factory (C++). Do not let the caller allocate an object whose size can change.
3. Ask what is available. Use a capability query instead of a version number, so a caller adapts to what the implementation provides.
4. Limit standard-library types in the boundary. A type such as `std::string` ties the caller to one toolchain (see `CPP_ABI.md`). Where a project accepts that tie, it MUST state the build rules.
5. Use fixed-size types, explicit enum underlying types and an explicit size or version member in each extensible structure.
6. Make an extension a new function, a new interface or a new optional field. Do not change a published declaration.
7. Test the oldest supported caller against the newest implementation before release.

---

## 8. Project-specific rules

A project that adopts these rules MAY add a `LOCAL_ABI.md` file. The file records the choices that this document leaves open and the rules that apply to that project only: the list of interfaces and their kind, the window, the build conditions of the callers, the version check between peers, the tool settings (header roots, compiler flags, waivers) and the test evidence. A rule in `LOCAL_ABI.md` MAY be stricter than a rule here. It MUST NOT be weaker.

---

## 9. Points to agree before adoption

| # | Point | Options |
|---|---|---|
| OP1 | The window (rule ABI-6). | This draft assumes two major versions. Stakeholders confirm it. A longer window makes removal slower. A shorter window protects callers less. |
| OP2 | Enforcement of the build rules of `CPP_ABI.md` in the build environment of the callers. | Check in the build environment, or document only. |
| OP3 | Location of the table that maps each interface revision to a release. | One table in the repository documentation, one in each release note, or a table that a script generates from the `@since` tags. |
| OP4 | A check for a newer client with an older server inside one major version (`PROTO_WIRE.md`). | Keep the check on major numbers only, or compare minor numbers. |
| OP5 | Use of `std::` types in a stable boundary for a new major version. | Keep them with documented build rules, or replace them with a C-style or fixed-layout boundary. |

---

## Appendix A. Revision history

| Version | Date | Summary |
|---|---|---|
| 0.1 | 2026-12-10 | First version. Generic rules for C, C++ and protobuf wire interfaces. |
| 0.2 | 2026-12-10 | Removes project-specific content. Adds section 8 for project-specific `LOCAL_ABI.md` files. |