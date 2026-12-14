---
module: Larboard
baseline: V1
version: "1.0"
platform: native
stability: experimental
description: |
  Provides access to YouTube certification scope information for porting layers to extend Firebolt Core client.

actions:
  - name: certScope
    description: Returns the YouTube Certification Scope applicable to this device.
    since: "1.0.0"
    result:
      type: string
      description: Applicable YouTube certification scope
    examples:
      - description: Retrieve certification scope
        result: "cert_scope_value"
---
