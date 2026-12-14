# Tasks

## 1. Update Discovery Spec

- [x] 1.1 Add EntityType enum definition with version: V2 tag to openspec/specs/api/core/discovery/spec.md and verify the enum has channel and program values
- [x] 1.2 Add version: V2 tag to watched action in openspec/specs/api/core/discovery/spec.md and verify the action is marked as V2
- [x] 1.3 Add entityType parameter with version: V2 tag to watched action params in openspec/specs/api/core/discovery/spec.md and verify the parameter references EntityType enum

## 2. Generator Version Parsing

- [x] 2.1 Add function to parse version tags from actions in generate_headers.py and verify it extracts version: V2 when present
- [x] 2.2 Add function to parse version tags from parameters in generate_headers.py and verify it extracts version: V2 when present
- [x] 2.3 Add function to parse version tags from types in generate_headers.py and verify it extracts version: V2 when present
- [x] 2.4 Add logic to assign action version as max of parameter versions in generate_headers.py and verify action with V2 parameter gets assigned to V2

## 3. Generator Model Type Versioning

- [x] 3.1 Add logic to generate versioned model types with C++ inheritance in generate_headers.py and verify WatchedParamsV2 extends WatchedParamsV1
- [x] 3.2 Generate WatchedParamsV1 struct in generate_headers.py and verify it contains V1 fields only
- [x] 3.3 Generate WatchedParamsV2 struct inheriting from WatchedParamsV1 in generate_headers.py and verify it contains only entityType field
- [x] 3.4 Generate WatchedParamsV2::write method calling parent::write in generate_headers.py and verify it calls WatchedParamsV1::write then writes entityType
- [x] 3.5 Generate WatchedParamsV2::read method calling parent::read in generate_headers.py and verify it calls WatchedParamsV1::read then reads entityType

## 4. Generator Enum Versioning

- [x] 4.1 Add logic to generate versioned enums in generate_headers.py and verify EntityTypeV2 enum is generated
- [x] 4.2 Generate EntityTypeV2ToString helper in generate_headers.py and verify it converts Channel to "channel" and Program to "program"
- [x] 4.3 Generate EntityTypeV2FromString helper in generate_headers.py and verify it converts "channel" to Channel and "program" to Program

## 5. Generator Interface Versioning

- [x] 5.1 Add logic to group actions by version in generate_headers.py and verify V1 bucket contains baseline actions, V2 bucket contains V1 + V2 actions
- [x] 5.2 Add logic to generate versioned interface classes with inheritance in generate_headers.py and verify IDiscoveryV2 extends IDiscoveryV1
- [x] 5.3 Generate IDiscoveryV1 interface with Watched(WatchedParamsV1) method in generate_headers.py and verify the method signature is correct
- [x] 5.4 Generate IDiscoveryV2 interface inheriting from IDiscoveryV1 in generate_headers.py and verify it inherits Watched from V1
- [x] 5.5 Add logic to generate version suffix for versioned actions in generate_headers.py and verify WatchedV2 method name is generated for V2 action
- [x] 5.6 Generate WatchedV2(WatchedParamsV2) method in IDiscoveryV2 in generate_headers.py and verify the method signature is correct

## 6. Generator Implementation Versioning

- [x] 6.1 Add logic to generate versioned implementation classes with inheritance in generate_headers.py and verify DiscoveryV2 extends DiscoveryV1
- [x] 6.2 Generate DiscoveryV1 class implementing IDiscoveryV1 in generate_headers.py and verify it implements Watched method
- [x] 6.3 Generate DiscoveryV2 class inheriting from DiscoveryV1 in generate_headers.py and verify it inherits Watched implementation from V1
- [x] 6.4 Generate WatchedV2 implementation in DiscoveryV2 in generate_headers.py and verify it implements the V2 method

## 7. Generator Handle Functions

- [x] 7.1 Add logic to generate handle functions per version in generate_headers.py and verify both V1 and V2 handle functions are generated
- [x] 7.2 Generate GetDiscoveryV1Handle function in generate_headers.py and verify it returns IDiscoveryV1&
- [x] 7.3 Generate GetDiscoveryV2Handle function in generate_headers.py and verify it returns IDiscoveryV2&

## 8. Generator Separate .cpp Files

- [x] 8.1 Add logic to generate separate .cpp files per version in generate_headers.py and verify both DiscoveryV1.cpp and DiscoveryV2.cpp are generated
- [x] 8.2 Modify generate_header to output to flat structure (src/core/DiscoveryV1.cpp) in generate_headers.py and verify the file path is correct
- [x] 8.3 Generate DiscoveryV1.cpp with V1 implementations in generate_headers.py and verify it contains DiscoveryV1 constructor, Watched implementation, and model serialization
- [x] 8.4 Generate DiscoveryV2.cpp with V2 implementations in generate_headers.py and verify it contains DiscoveryV2 constructor, WatchedV2 implementation, and V2 model serialization
- [x] 8.5 Update header generation to include all versioned interfaces and types in generate_headers.py and verify Discovery.h contains IDiscoveryV1, IDiscoveryV2, DiscoveryV1, DiscoveryV2, and all model types

## 9. SO Version Increment

- [x] 9.1 Increment src/core/SO_VERSION from 1 to 2 and verify the file contains the new value

## 10. Test and Verify

- [x] 10.1 Run generator on Discovery spec and verify Discovery.h is generated with versioned interfaces
- [x] 10.2 Verify DiscoveryV1.cpp is generated with correct V1 implementations
- [x] 10.3 Verify DiscoveryV2.cpp is generated with correct V2 implementations
- [x] 10.4 Verify WatchedParamsV2 write method calls parent write then handles entityType by inspecting generated code
- [x] 10.5 Verify WatchedParamsV2 read method calls parent read then handles entityType by inspecting generated code
- [x] 10.6 Verify EntityTypeV2 enum and helpers are generated correctly by inspecting generated code
- [x] 10.7 Verify build succeeds for DiscoveryV1 and DiscoveryV2 libraries
- [x] 10.8 Verify GetDiscoveryV1Handle and GetDiscoveryV2Handle functions are generated and link correctly
