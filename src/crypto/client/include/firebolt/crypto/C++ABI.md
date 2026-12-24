# C++ ABI Rules

**Status:** Draft for agreement. The rules are not yet adopted.
**Version:** 0.3
**Applies to:** public C++ headers that a caller compiles into its own binary.
**General rules:** [`ABI.md`](ABI.md). **C rules:** [`C_ABI.md`](C_ABI.md). **Wire rules:** [`PROTO_WIRE.md`](PROTO_WIRE.md). **Tools:** [`abitest/`](../working/abitest/README.md).

The key words MUST, MUST NOT, SHOULD, SHOULD NOT and MAY have the meaning in RFC 2119. The rules assume the Itanium C++ ABI (GCC and Clang on Linux), where the virtual functions of a class take vtable slots in declaration order.

---

## 1. Why C++ needs rules

A virtual function is called by its slot number in the vtable. A header change that adds, removes or reorders a virtual function changes the slot numbers. Code that was built against the older header then calls the wrong function, or reads past the end of a vtable. This applies in both directions: the implementation calls interfaces that the caller implements by slot number, and the caller calls interfaces that the implementation provides by slot number.

Opening the implementation with `dlopen()` does not remove the dependency. `dlopen()` delays the symbol lookup. The vtable layout is fixed when the caller is compiled.

Two kinds of interface exist:

- **Caller-implemented interface.** The caller implements it and the implementation calls it. Example: a listener interface such as `IWidgetListener`.
- **Implementation-provided interface.** The implementation provides it and the caller calls it. Example: `IWidget`, and the factories that create it.

---

## 2. Interfaces

- **ABI-CPP1.** A published interface MUST NOT change. Do not add, remove, reorder or change a virtual function. This applies to both kinds of interface and includes a new function at the end of the vtable.
- **ABI-CPP2.** A new function or callback MUST be in a new revision: a new interface that derives from the published interface.

  ```cpp
  class IFoo2 : public IFoo
  {
  public:
      void onBar(int32_t id) override { onBar(id, ""); }              // forwards to the new callback
      virtual void onBar(int32_t id, const std::string &extra) = 0;   // the new callback
  };
  ```

- **ABI-CPP3.** The party that uses a revision MUST obtain it with `dynamic_cast<IFoo2 *>()` on the object it already has. If the cast returns null, the object is older, and the party MUST behave as the earlier release behaved. It MUST NOT call a function that is not in the published interface unless the cast succeeded. The implementation does this for a caller-implemented interface. The caller does this for an implementation-provided interface. The cast reads type information. It never reads a vtable slot, so it is safe for an object that has a short vtable.
- **ABI-CPP4.** A class that the caller allocates MUST NOT get a new data member. The size of the class changes, and the implementation reads past the end of an older object. Use a derived class that is found with `dynamic_cast`, or an extensible structure with a size member (rule ABI-CPP13).
- **ABI-CPP5.** A new revision MUST derive from the previous revision. `IFoo3` derives from `IFoo2`.
- **ABI-CPP6.** A revision that replaces an older function SHOULD give the older function a default body that forwards to the new function. A caller then implements only the new function.
- **ABI-CPP7.** A default body in a published interface gives source compatibility only. It does not give binary compatibility, because a new virtual function in a published interface still moves the vtable. A default body MAY be used only inside a new revision.
- **ABI-CPP8.** The name of a revision MUST be the interface name followed by a revision number: `IFoo2`, `IFoo3`. The number MUST NOT be the product release number.
- **ABI-CPP9.** A class that derives from a revision and overrides only one overload of a function hides the other overload. The class SHOULD add a using-declaration, for example `using IFoo2::onBar;`. The compiler can warn with `-Woverloaded-virtual`.

---

## 3. Functions, types and values

- **ABI-CPP10.** A function MUST NOT change its parameters, parameter types, `const` qualification, reference qualification, `noexcept` specification or return type. To add a parameter, add a new function or overload in a new revision. The older function stays.
- **ABI-CPP11.** An inline function in a header MUST NOT change. The caller contains the older inline code. A header-defined function that the implementation also relies on is a source of silent incompatibility.
- **ABI-CPP12.** A default argument MUST NOT be added or changed across the boundary. The caller compiles the default.
- **ABI-CPP13.** A structure that the caller allocates and the implementation reads or writes SHOULD start with a `uint32_t size` member that holds `sizeof` of the structure at the time the caller was built, and MUST NOT have members removed or reordered. New members are appended in a new release. The implementation reads a member only if `size` shows that the member exists. Use a "populated" bitmap for optional members.
- **ABI-CPP14.** An enum in a public header MUST have an explicit underlying type (`enum class E : uint32_t`). A new value that the caller can receive follows rule ABI-8. A new value that the caller sends MAY be added. An implementation that does not know the value MUST return a defined error.
- **ABI-CPP15.** A public class MUST have a virtual destructor if it is deleted through a base pointer. An interface that is not deleted through the interface SHOULD have a protected, non-virtual destructor. A destructor MUST NOT change from one to the other in a published interface.
- **ABI-CPP16.** A published class MUST NOT change its base classes, base order or inheritance kind (virtual or not). Multiple inheritance and virtual inheritance make the layout depend on the full base list. A new interface SHOULD use single inheritance.
- **ABI-CPP17.** A public header MUST NOT expose a template whose instantiation the caller compiles and the implementation also uses, unless the template layout is frozen. A change to the template changes the layout on one side only.
- **ABI-CPP18.** A public header MUST NOT define a non-const global or static member variable that the caller and the implementation both use. Each binary can get its own copy.
- **ABI-CPP19.** Ownership of an object that crosses the boundary MUST be explicit. The party that allocates an object MUST be the party that frees it, or the object MUST carry its own deleter (for example `std::shared_ptr` with a custom deleter, or a `release()` function). Do not free memory that the other binary allocated with a different allocator.
- **ABI-CPP20.** An exception MUST NOT cross the boundary. A function that the other side calls MUST catch every exception and report failure through its return value.
- **ABI-CPP21.** A final class or a function that is marked `final` MUST NOT lose `final` in a later release. A class that was not final and was subclassed by a caller MUST NOT become final. Interfaces that callers implement SHOULD NOT be marked `final`.
- **ABI-CPP31.** A public header SHOULD NOT use `std::variant` in a function signature or in a structure that crosses the boundary. A new alternative can change the size, the alignment or the destructor of the variant. Use a structure with a size member (rule ABI-CPP13) and an explicit discriminator member. If a variant cannot be avoided, all of these conditions MUST hold:
  - The variant is a member of a structure that is passed by pointer or reference. It is not in a function signature.
  - The structure is never copied or moved across the boundary.
  - A new alternative is appended to the end of the list. It does not change the size or the alignment of the variant.
  - The sender stores a new alternative only for a peer that opted in (rule ABI-8).
  - The receiver compares `index()` with `std::variant_size_v` of its own compiled type before it calls `std::visit()`, and ignores an index that it does not know.
- **ABI-CPP32.** Code that receives an enum value MUST accept a value that it does not know. A `switch` on the value MUST have a `default` case, or MUST set every variable that its case labels assign before the `switch`. Code MUST NOT use a `static_assert` or a template that depends on the number of enumerators. Code MUST check a value against the array bounds before it uses the value as an index.
- **ABI-CPP33.** An interface class SHOULD delete its copy and move constructors and its copy and move assignment operators. This prevents slicing and accidental copies of an object that the other side owns. The deleted members do not change the vtable or the size. A revision SHOULD do the same. A published interface that is copyable MUST NOT become non-copyable, because that breaks the source of a caller that copies it.

---

## 4. Standard-library types in the boundary

`std::string`, `std::vector`, `std::shared_ptr` and similar types have a layout that depends on the standard library and its build options. A caller and an implementation that use these types in the boundary share objects of those types.

- **ABI-CPP22.** A project that uses standard-library types in the boundary MUST state the build rules of section 5 and MUST check them (rule ABI-18, gate in `ABI.md`).
- **ABI-CPP23.** A new boundary SHOULD prefer fixed-layout types: fixed-width integers, `const char *` with a length, and structures with a size member. The project decides whether to accept standard-library types (open point OP5 in `ABI.md`).
- **ABI-CPP24.** A type that is returned or passed by value MUST be a type whose layout and special members are frozen. Passing a record by value ties the caller to its layout and to the calling convention.

---

## 5. Build rules for the caller

The caller MUST use these settings. They hold when the boundary contains standard-library objects.

The platform values and the enforcement for these rules are in [`CPP_APP_BUILD.md`](CPP_APP_BUILD.md).

- **ABI-CPP25.** The caller MUST use the same compiler family and a compatible standard library as the delivered implementation.
- **ABI-CPP26.** The caller MUST use the same value of `_GLIBCXX_USE_CXX11_ABI` as the implementation, and a compatible `-fabi-version`.
- **ABI-CPP27.** The caller MUST compile with run-time type information (RTTI). It MUST NOT use `-fno-rtti`. The revision rules use `dynamic_cast` on caller objects. A `dynamic_cast` on an object from a library that is built with `-fno-rtti` crashes the process (this is observed on Linux with GCC and libstdc++).
- **ABI-CPP28.** The caller MUST NOT use flags that change layout, such as `-fshort-enums` or a changed structure packing.
- **ABI-CPP29.** Public types MUST have default symbol visibility, so that type information matches across the boundary. A header with `-fvisibility=hidden` MUST mark public types as visible.
- **ABI-CPP30.** The caller SHOULD open the implementation with consistent `dlopen()` flags, and SHOULD record the release of the headers that it compiled against.

---

## 6. Changes that are source compatible and binary incompatible

A reviewer rejects these in a published interface when ABI compatibility is required:

| Change | Why it breaks |
|---|---|
| A new virtual function in an existing interface (at the end, with a default body) | The vtable gets a longer table. A caller or implementation that was built earlier has a shorter vtable. |
| A virtual function moves up or down | The slot numbers change. |
| A new parameter with a default argument | The caller compiles the default. The symbol name changes. |
| A new data member | The object size changes. |
| An enum value that the caller can receive | An old caller cannot handle the value. |
| A change from a non-inline to an inline function, or the reverse | The old caller keeps the old code, or looks for a symbol that is gone. |

The `abidiff` tool reports changes to the vtable and to the object size as incompatible. The test framework in `abitest/` demonstrates each of these changes.

---

## Appendix A. Revision history

| Version | Date | Summary |
|---|---|---|
| 0.1 | 2026-12-10 | First version. C++ rules for interfaces, functions, types, standard-library use and caller build settings. |
| 0.2 | 2026-12-10 | Adds rules ABI-CPP31 (`std::variant`), ABI-CPP32 (receiver handling of unknown enum values) and ABI-CPP33 (non-copyable interfaces). |
| 0.3 | 2026-12-14 | Adds a cross-reference from section 5 to `CPP_APP_BUILD.md`, which holds the platform values and enforcement. |