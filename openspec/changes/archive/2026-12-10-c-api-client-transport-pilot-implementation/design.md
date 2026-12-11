# Design

## Context

The existing C++ FireboltClient, WebSocketTransport, SecureTransport, and generated interfaces (Accessibility, Advertising, Discovery, etc.) are fully implemented and tested. The C API headers are generated with well-defined C structs and function declarations, but the C wrapper implementations in `src/c/` are placeholder skeletons with TODO comments. The archived `c-api-migration` change completed header generation but left the actual C/C++ bridging unimplemented.

## Goals / Non-Goals

**Goals:**
- Implement C wrappers that bridge to existing C++ FireboltClient and transport implementations
- Validate the bridging patterns through pilot interfaces (Advertising, Discovery, Accessibility)
- Document the patterns and learnings to inform future code generation decision
- Maintain ABI stability through opaque handles and C struct definitions

**Non-Goals:**
- Implementing all 20+ interfaces (pilot only)
- Code generation for C wrappers (decision deferred after pilot)
- Async callback pattern for operations (start with blocking get)
- Thread-local handle maps (start with global maps)
- Complex error classification (start with basic bool return)
- Modifying existing C++ implementation (reuse without changes)

## Decisions

### 1. Reuse Existing C++ Implementation

**Decision:** C wrappers call existing C++ FireboltClient, WebSocketTransport, SecureTransport, and generated interfaces without modification.

**Rationale:**
- Battle-tested JSON-RPC handling, event routing, lifetime management, and connection management
- Single source of truth - bug fixes automatically benefit both C++ and C users
- Thin translation layer reduces maintenance burden
- Avoids reimplementing complex networking and RPC logic in C

**Alternatives considered:**
- Pure C implementation: Would require full rewrite of RPC stack, error-prone and high maintenance
- Hybrid approach: Partial C implementation would increase complexity without clear benefit

### 2. Handle Management: Global Maps with Incrementing IDs

**Decision:** Use global `std::unordered_map<uint64_t, T*>` for handle-to-object mapping with monotonically incrementing handle IDs.

**Rationale:**
- Simple implementation for initial pilot
- Sufficient for single-threaded use cases
- Can upgrade to thread-local or generational handle pool if needed
- Opaque handles (void*) maintain ABI stability

**Alternatives considered:**
- Thread-local maps: More complex, not needed for initial pilot
- Generational handle pool: Over-engineering for now, can add later if handle reuse becomes an issue

### 3. Type Conversion: C Structs for Simple, String Encoding for Arrays

**Decision:** Use C structs for models with only primitive fields, and comma-separated string encoding for array fields.

**Rationale:**
- C structs provide ergonomic field access for simple types
- String encoding avoids fixed-size array limitations
- Generator can automatically decide based on field types
- Complex nested structures use opaque handles

**Alternatives considered:**
- Fixed-size arrays in structs: Would truncate data and waste memory
- Opaque handles for everything: Too verbose, loses C struct syntax benefits
- Dynamic allocation with accessor functions: More complex, not needed for pilot

### 4. Callback Bridging: Lambda Wrappers with User Data

**Decision:** Store C callback and user data in a map, use C++ lambda wrapper to invoke C callback with captured context.

**Rationale:**
- Maintains C callback signature while using C++ event system
- User data allows callers to associate context with callbacks
- Lambda wrapper handles type conversion (C++ model → C struct)
- Consistent with existing C++ callback pattern

**Alternatives considered:**
- Direct C callback registration: Would require C++ transport to understand C callbacks
- Function pointer casting: Type-unsafe and error-prone

### 5. Operation/Subscription Handle Management: Separate Maps

**Decision:** Maintain separate handle maps for operations and subscriptions, each with their own handle ID sequence.

**Rationale:**
- Clear separation of concerns between operations and subscriptions
- Different lifetimes (operations complete, subscriptions persist)
- Easier to debug and reason about handle types
- Can unify later if needed without breaking ABI

**Alternatives considered:**
- Single unified handle map with type tags: More complex, type tags add overhead
- Handle IDs include type in high bits: Reduces handle space, more complex

### 6. String Lifetime: Caller-Owned for Inputs, Library-Owned for Outputs

**Decision:** C strings passed as inputs remain caller-owned. C strings in output structs are library-owned and valid until the struct is destroyed or the next call.

**Rationale:**
- Simplest model for initial implementation
- Consistent with many C APIs (SQLite, OpenSSL)
- Can be refined to explicit lifetime management if needed

**Alternatives considered:**
- Copy all strings: Performance overhead, memory leaks if not freed
- Require caller to free all strings: Error-prone, easy to leak

### 7. Pilot Interface Selection: Advertising, Discovery, Accessibility

**Decision:** Implement Advertising (structured response with enums), Discovery (complex request params), and Accessibility (events with structured payloads) as pilot interfaces.

**Rationale:**
- Advertising: Tests enum conversion and structured response
- Discovery: Tests complex request params with required/optional fields
- Accessibility: Tests event subscription and array conversion
- Collectively covers the key patterns needed for all interfaces

**Alternatives considered:**
- Simple interfaces only (Device, Metrics): Would miss complex patterns
- All interfaces at once: Too large for pilot, harder to validate patterns

### 8. Build Environment: Docker for Cross-Platform Compatibility

**Decision:** Use Docker for building and testing to avoid websocketpp compilation issues on Mac and potential protoc issues for secure transports.

**Rationale:**
- Existing Dockerfile already configured with Ubuntu 24.04, WebSocket++ 0.8.2, Asio 1.12.2, Protobuf 3.21.12
- Avoids platform-specific compilation issues with websocketpp on Mac
- Provides consistent build environment for protoc when implementing secure transports
- docker-compose.yml includes build and test services for websocket and eyil profiles
- Interactive shell service available for manual builds

**Alternatives considered:**
- Native Mac build: Faces websocketpp compilation issues, potential protoc issues
- Cross-platform native builds: Would require per-platform configuration and testing
- CI-only Docker: Would leave local development inconsistent

## Risks / Trade-offs

### Risk: String Lifetime Confusion

**Mitigation:** Document string ownership clearly in headers. Consider adding explicit lifetime management functions in future if issues arise.

### Risk: Global Handle Maps Not Thread-Safe

**Mitigation:** Document single-threaded assumption for initial pilot. Upgrade to mutex-protected or thread-local maps if threading is needed.

### Risk: Memory Leaks if Users Forget to Call *_destroy()

**Mitigation:** Clear documentation of ownership rules in headers. Consider RAII C++ wrapper library in future.

### Trade-off: String Encoding for Arrays Limits Functionality

**Mitigation:** Document max string lengths. For models that may grow beyond limits, use opaque handles instead of string encoding.

### Trade-off: Global Handle Maps Limit Scalability

**Mitigation:** Monitor handle usage. Upgrade to generational handle pool if handle reuse becomes an issue.

## Migration Plan

### Phase 1: Implement Client and Transport Wrappers
- Implement `firebolt_client.cpp` with lifecycle, send, subscribe
- Implement `firebolt_transport.cpp` with WebSocket and Secure transport
- Add unit tests for handle management

### Phase 2: Implement Pilot Interface Wrappers
- Implement `firebolt_advertising.cpp` with advertisingId method
- Implement `firebolt_discovery.cpp` with watched method
- Implement `firebolt_accessibility.cpp` with properties and events
- Add integration tests for each pilot interface

### Phase 3: Validate Patterns and Document Learnings
- Run tests and identify edge cases
- Document common patterns for type conversion
- Document callback bridging patterns
- Evaluate whether code generation is warranted for remaining interfaces

### Phase 4: Decision on Code Generation
- Based on pilot learnings, decide whether to:
  - Handwrite remaining interfaces (if patterns are simple)
  - Develop code generator (if patterns are complex and repetitive)
  - Hybrid approach (handwrite complex cases, generate simple ones)

## Open Questions

None at this time. The design is sufficiently detailed to proceed with implementation.
