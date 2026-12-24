---
module: Window
baseline: V1
version: "9.0"
platform: native
stability: stable
description: |
  Provides window key intercept management.
  Apps can intercept keys when active but not focused.

actions:
  - name: addKeyIntercepts
    description: |
      Adds the supplied list of keys to the set of keys that are received by this app
      when it is in the Active lifecycle state but not in focus. The key is represented
      by the JS event.key attribute defined in the Firebolt Key Codes Specification.
    since: "9.0.0"
    params:
      - name: keys
        type: array
        items:
          type: string
        required: true
        description: Unordered list of key names to intercept
    result: null
    examples:
      - description: Add volume keys to intercept
        params:
          keys:
            - "ArrowUp"
            - "ArrowDown"
        result: null

  - name: removeKeyIntercepts
    description: |
      Removes the supplied list of keys from the set of keys that are received by this
      app when it is in the Active lifecycle state but not in focus. The key is represented
      by the JS event.key attribute defined in the Firebolt Key Codes Specification.
    since: "9.0.0"
    params:
      - name: keys
        type: array
        items:
          type: string
        required: true
        description: Unordered list of key names to remove from intercept
    result: null
    examples:
      - description: Remove volume keys from intercept
        params:
          keys:
            - "ArrowUp"
            - "ArrowDown"
        result: null
---
