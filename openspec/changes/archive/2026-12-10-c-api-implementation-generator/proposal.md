# Proposal

## Why

The C API pilot validated the implementation patterns for 3 interfaces (Advertising, Discovery, Accessibility), but 15 core interfaces remain as TODO placeholders in `src/c/`. Hand-writing 300+ C API wrapper functions across 15 interfaces using the same repetitive patterns would be error-prone and inefficient. A code generator that produces the C API wrapper implementations (C++ code that bridges C headers to existing C++ interfaces) will scale the validated patterns across all pending interfaces while reducing maintenance burden.

## What Changes

- Create `tools/generate_c_implementations.py` - a Python script that reads C headers and C++ interfaces to generate C API wrapper implementations
- Generate C API wrapper implementations for 15 pending core interfaces: Device, Actions, AppSession, Audio, AudioOutput, Display, Lifecycle2, Localization, Metrics, Network, Presentation, SpeechSynthesis, Stats, TextToSpeech, VideoOutput, Window
- Generate test stubs for all 15 interfaces following the async callback pattern from the pilot
- Update build system (`src/c/CMakeLists.txt`, `tests/c/CMakeLists.txt`) to compile generated implementations and tests
- Document generator usage and update implementation patterns with generator learnings

## Capabilities

### New Capabilities

- `c-api-implementation-generator`: Code generation capability that produces C API wrapper implementations (C++ code in `src/c/` that bridges to existing C++ interfaces), applying the validated patterns from the C API pilot across all pending core interfaces.

### Modified Capabilities

None. This is an implementation generator that produces C API wrapper code; it does not change spec-level behavior of existing capabilities.

## Impact

- **New generator script**: `tools/generate_c_implementations.py` reads C headers and C++ interfaces to generate C API wrapper implementations
- **Generated implementations**: 15 new C API wrapper files in `src/c/` replacing TODO placeholders with actual implementations
- **Generated tests**: 15 new test files in `tests/c/` following the async callback pattern
- **Build system updates**: CMakeLists.txt files updated to compile generated files
- **Existing code**: C++ core interfaces in `include/firebolt/core/` are reused without modification; C headers are already generated
- **Dependencies**: Generator depends on Python 3, existing C headers in `include/firebolt/c/`, and C++ interfaces in `include/firebolt/core/`
