---
module: Stats
baseline: V1
version: "9.0"
platform: native
stability: stable
description: |
  Provides access to container memory usage statistics.
  Apps can monitor user and GPU memory consumption.

properties:
  - name: memoryUsage
    description: |
      Returns information about container memory usage, in bytes.
      Includes both user memory and GPU memory with their limits.
    since: "9.0.0"
    result:
      $ref: "#/types/MemoryUsage"
    examples:
      - description: Memory usage information
        result:
          userMemoryUsed: 1073741824
          userMemoryLimit: 2147483648
          gpuMemoryUsed: 536870912
          gpuMemoryLimit: 1073741824

types:
  - name: MemoryUsage
    kind: object
    description: Container memory usage information in bytes.
    properties:
      - name: userMemoryUsed
        type: unsigned
        required: true
        description: User memory currently in use
      - name: userMemoryLimit
        type: unsigned
        required: true
        description: User memory limit
      - name: gpuMemoryUsed
        type: unsigned
        required: true
        description: GPU memory currently in use
      - name: gpuMemoryLimit
        type: unsigned
        required: true
        description: GPU memory limit
---
