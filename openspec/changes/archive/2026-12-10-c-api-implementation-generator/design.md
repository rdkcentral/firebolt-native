# Design

## Context

The C API pilot (c-api-client-transport-pilot-implementation) validated implementation patterns for 3 interfaces (Advertising, Discovery, Accessibility). The pilot documented repetitive patterns suitable for code generation: handle management, interface retrieval, lifecycle functions, type conversion, and callback bridging. See `openspec/changes/archive/2026-12-10-c-api-client-transport-pilot-implementation/implementation-patterns.md` for the validated patterns.

Currently, 15 core interfaces have C headers generated but C++ wrapper implementations are TODO placeholders in `src/c/`. The existing `scripts/generate_c_headers.py` generates C headers from OpenSpec specs but produces only TODO implementation stubs, not actual C++ wrapper code.

## Goals / Non-Goals

**Goals:**
- Generate C++ wrapper implementations from existing C headers and C++ interfaces
- Apply validated patterns from the pilot across all 15 pending core interfaces
- Preserve manual implementations for complex cases that require human judgment
- Generate test stubs following the pilot's async callback pattern

**Non-Goals:**
- Generating C headers (existing script handles this)
- Modifying C++ core interface implementations
- Changing the async callback pattern validated in the pilot
- Extension interfaces (larboard, nrdp) - out of scope
- Full automation of complex event subscription cases - these may need manual patches

## Decisions

### 1. Generator Input: C Headers and C++ Interfaces

**Decision:** The generator reads existing C headers from `include/firebolt/c/*.h` and C++ interface headers from `include/firebolt/core/*.h` to generate C++ wrapper implementations.

**Rationale:**
- C headers already define the public API contract (function signatures, structs)
- C++ headers define the implementation target (method signatures, return types)
- Avoids re-parsing OpenSpec specs which the header generator already processes
- Leverages existing type information without introducing another source of truth

**Alternatives considered:**
- Generate from OpenSpec specs directly: Would duplicate work of header generator and need to reconcile with generated headers
- Generate from stub implementations: Would only capture TODO patterns, not the actual API contract

### 2. Parsing Strategy: Regex-Based for Both Headers

**Decision:** Use regex-based parsing for both C headers and C++ interface headers, since both follow consistent patterns in this codebase.

**Rationale:**
- C headers and C++ interface headers both follow consistent, structured patterns
- Avoids pycparser dependency complexity in externally-managed Python environments
- Sufficient for the structured headers in this codebase
- Simpler to maintain and debug

**Alternatives considered:**
- pycparser for C headers: More robust but requires complex dependency setup
- Clang LibTooling: More robust but requires building LLVM/Clang, heavy dependency

### 3. Type Mapping: Direct Table vs Inference

**Decision:** Use a direct type mapping table from C++ types to C types, with special handling for FireboltOperation<T> return types.

**Rationale:**
- C++ interfaces use FireboltOperation<T> for async methods, need to unwrap T
- Mapping is deterministic and finite (bool, string, int64_t, uint64_t, double, structs)
- Table is easier to maintain than inference rules
- Can be extended as new types are added

**Alternatives considered:**
- Type inference from C++ templates: More complex, harder to debug
- Runtime type inspection: Not applicable to header-only parsing

### 4. Code Generation: Template-Based vs AST-Based

**Decision:** Use Jinja2 templates with context data extracted from headers, not AST-based code generation.

**Rationale:**
- Templates are easier to read and modify than AST manipulation
- Patterns are repetitive and well-structured from pilot validation
- Template changes don't require understanding the generator's internal AST
- Easier to add special cases for complex patterns

**Alternatives considered:**
- AST-based generation: More flexible but harder to understand and debug
- String concatenation: Brittle, hard to maintain

### 5. Handle Management: Global Maps with Mutex

**Decision:** Generate global `std::unordered_map` with `std::mutex` protection for each interface, following the pilot pattern.

**Rationale:**
- Pilot validated this pattern as simple and effective
- Mutex provides thread safety without requiring thread-local storage
- Consistent across all interfaces for predictability

**Alternatives considered:**
- Thread-local maps: More complex, not needed for initial implementation
- Generational handle pool: Over-engineering for now

### 6. String Lifetime: Static Storage for Output Strings

**Decision:** Use static storage for output strings in structs, valid until the next call or struct destruction, matching the pilot's approach.

**Rationale:**
- Consistent with pilot implementation
- Simplest model for initial generator
- Can be refined later if issues arise

**Alternatives considered:**
- Caller-owned strings with explicit free: More complex, error-prone
- Copy all strings: Performance overhead

### 7. Manual Implementation Preservation: TODO Detection

**Decision:** Generator detects existing non-TODO implementations and skips generating code for those functions, preserving manual work.

**Rationale:**
- Allows manual patches for complex cases (event subscriptions, nested type conversions)
- Prevents overwriting validated manual implementations
- Enables hybrid approach: generate simple patterns, hand-write complex ones

**Alternatives considered:**
- Always regenerate: Would lose manual patches
- Never regenerate: Defeats purpose of generator

### 8. Test Stub Generation: Async Callback Pattern

**Decision:** Generate test stubs following the async callback pattern from `test_accessibility.cpp`, not the simpler blocking pattern.

**Rationale:**
- Pilot validated async pattern as the correct approach
- C++ interfaces return FireboltOperation<T> which is async by nature
- Consistent test pattern across all interfaces

**Alternatives considered:**
- Blocking test pattern: Would not match actual C++ behavior
- No test generation: Would leave testing entirely manual

## Risks / Trade-offs

### Risk: Type Mapping Incompleteness

**Mitigation:** Start with the types used in the 15 pending interfaces. Add new type mappings as needed when generator encounters unknown types. Log warnings for unmapped types.

### Risk: Complex Event Subscription Cases

**Mitigation:** Generate basic event subscription code but mark complex cases with `// MANUAL REVIEW` comments. Allow manual patches after generation. Document which patterns require manual review.

### Risk: C++ Header Pattern Changes

**Mitigation:** Generator assumes specific patterns from current C++ interface headers. If patterns change, generator may need updates. Add validation step to check for expected patterns before generation.

### Risk: Overwriting Manual Implementations

**Mitigation:** Strict TODO detection: only generate when function body is exactly `// TODO: ...` or minimal placeholder. Add `--dry-run` flag to preview changes before writing.

### Trade-off: Parser Simplicity vs Robustness

**Mitigation:** Use pycparser for C headers (handles edge cases) and regex for C++ (simpler pattern). If regex fails, fall back with clear error message requiring manual fix.

## Migration Plan

### Phase 1: Generator Implementation
- Implement C header parser using pycparser
- Implement C++ interface parser using regex
- Create Jinja2 templates for code generation
- Implement type mapping table
- Add TODO detection logic

### Phase 2: Generator Validation
- Run generator on pilot interfaces (Advertising, Discovery, Accessibility)
- Compare generated code with manual implementations
- Adjust templates and type mappings to match pilot patterns
- Verify generated code compiles

### Phase 3: Generate Pending Interfaces
- Run generator on 15 pending core interfaces
- Review generated code for each interface
- Apply manual patches for complex cases
- Update build system to compile generated implementations

### Phase 4: Test Generation
- Generate test stubs for all 15 interfaces
- Implement actual tests for a subset to validate pattern
- Update build system to compile generated tests

### Phase 5: Documentation
- Document generator usage and command-line options
- Update implementation patterns document with generator learnings
- Document which patterns require manual patches

## Open Questions

None at this time. The design is sufficiently detailed to proceed with implementation.
