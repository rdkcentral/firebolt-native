---
module: Presentation
baseline: V1
version: "9.0"
platform: native
stability: stable
description: |
  Provides access to presentation focus state.
  Provided for apps/runtimes that cannot use Wayland.

properties:
  - name: focused
    description: |
      Whether the app is in focus, i.e. receiving key presses.
      Provided for those apps/runtimes that cannot use Wayland.
    since: "8.0.0"
    result:
      type: bool
      description: Whether app is focused
    examples:
      - description: App is focused
        result: true

events:
  - name: onFocusedChanged
    description: Event for when Presentation.focused changed.
    since: "8.0.0"
    params: []
    payload:
      type: bool
    examples:
      - description: Focus state changed
        params: true
---
