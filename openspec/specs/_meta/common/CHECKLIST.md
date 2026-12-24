# Common Implementation Review Checklist

Use when reviewing client code on ANY surface. Each item maps to a requirement
in `spec.md`. Surface checklists (`_meta/<surface>/CHECKLIST.md`) should
reference these items rather than restate them.

## Pimpl / ABI Stability

- [ ] Public headers contain only declarations, forward declarations, and
      standard library types — no implementation members.
- [ ] Every public class hides state behind `struct Impl;` +
      `std::unique_ptr<Impl>` (or `shared_ptr<ISomethingState>` equivalent).
- [ ] Implementation struct is defined only in `.cpp` / private headers.
- [ ] No STL types with unstable ABI and no third-party headers appear in
      public headers.
- [ ] For `unique_ptr<Impl>` members, any special member that destroys or
      resets the pointer (destructor, move constructor, move assignment)
      must be declared in the header and defined (`= default` is fine) in
      the `.cpp` where `Impl` is complete — inline definitions make consumer
      code fail to compile on GCC/libstdc++ (`sizeof`/`delete` on incomplete
      type). `shared_ptr<Impl>` is exempt (type-erased deleter).

## Transport Injection

- [ ] Client constructors accept a transport interface; no transport is
      constructed or discovered inside client code.
- [ ] Transport configuration (URL, credentials, socket path) lives in the
      transport implementation, not the client.

## Boundary Types

- [ ] No template parameters appear in public method signatures — concrete
      named types only.
- [ ] Request-style APIs return operation objects supporting async callback,
      sync wait-with-timeout, and a dedicated error channel.
- [ ] Event-style APIs return subscription objects supporting explicit
      unsubscribe, destruction cleanup, and cancelled-event delivery.

## Testing

- [ ] Public classes have unit tests driven by a mock transport.
- [ ] Tests cover success, error, timeout, and unsubscribe/cancel paths.

## ABI Governance (see ABI.md / C++ABI.md for rule IDs)

- [ ] Interface change is classified (additive / new-revision / visible /
      breaking) before review; classification follows `ABI.md` §3.
- [ ] New public types have `@brief` + `@since`; new functions have `@brief`,
      `@param`, `@retval`/`@return` (ABI-12, ABI-13).
- [ ] New functions report failure via return value; none added returning
      `void` (ABI-14).
- [ ] No published declaration, vtable entry, or signature was modified;
      additions follow the surface's versioning mechanism (ABI-CPP1/CPP2).
- [ ] Deprecated items still work inside the declared window (ABI-10/11).
- [ ] Release ran ABI verification gates: layout diff, old-caller build,
      old-caller run (ABI-17).
- [ ] Surface's ABI policy file (`LOCAL_ABI.md` or equivalent) records
      window, build rules, interface inventory (ABI.md §8).

## Conventions

- [ ] New files carry the standard copyright + Apache-2.0 license header.
- [ ] Naming and formatting match neighboring files in the same surface.
