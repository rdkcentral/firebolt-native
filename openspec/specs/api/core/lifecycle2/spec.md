---
module: Lifecycle2
baseline: V1
version: "9.0"
platform: native
stability: stable
description: |
  Manages the lifecycle state of an app as controlled by the platform.
  Apps must subscribe to onStateChanged before the platform will transition
  them out of the initializing state.

  Note: This module is named "Lifecycle2" intentionally. The name "Lifecycle"
  is reserved by Firebolt versions prior to 9.

actions:
  - name: close
    description: |
      Request the platform to deactivate the app, and possibly take further action.
      type deactivate: app is deactivated (if active) - typically a user closing an app.
      type unload: app is deactivated (if active) and terminated - typically an app has detected an error.
      type killReload: app is killed, then reloaded to paused or suspended (by policy).
      type killReactivate: app is killed, reloaded, then activated.
      window.close() maps to unload. window.minimize() maps to deactivate.
      Module is named Lifecycle in C++ Client Library.
    since: "8.0.0"
    params:
      - name: type
        type:
          $ref: "#/types/CloseType"
        required: true
        description: Type of close operation
    result: null
    examples:
      - description: Deactivate app
        params:
          type: "deactivate"
        result: null

  - name: state
    description: |
      Returns the current lifecycle state of the app.
      The first lifecycle state that can be observed by an app/runtime is the initializing state.
      Apps/runtimes should ordinarily use state change notifications rather than this method.
    since: "8.0.0"
    params: []
    result:
      $ref: "#/types/LifecycleState"
    examples:
      - description: App is active
        result: "active"

types:
  - name: LifecycleState
    kind: enum
    description: |
      Lifecycle state of an app managed by the platform.

      Valid transitions:
        initializing → paused | suspended
        paused → active | suspended
        active → paused
        suspended → paused | hibernated
        hibernated → suspended
        any → terminating
    values:
      - id: "initializing"
        description: App is starting up; first observable state
      - id: "paused"
        description: Foreground but not interactive
      - id: "active"
        description: Foreground and interactive
      - id: "suspended"
        description: Background
      - id: "hibernated"
        description: Deep background with reduced resources
      - id: "terminating"
        description: Being shut down; terminal state

  - name: StateChangedEvent
    kind: object
    description: |
      Payload for a lifecycle state transition notification.
      Always carries exactly one state transition.
    properties:
      - name: oldState
        $ref: "#/types/LifecycleState"
        required: true
        description: The state the app transitioned from
      - name: newState
        $ref: "#/types/LifecycleState"
        required: true
        description: The state the app transitioned to

  - name: CloseType
    kind: enum
    description: Type of close operation.
    values:
      - id: "deactivate"
        description: App is deactivated (if active)
      - id: "unload"
        description: App is deactivated (if active) and terminated
      - id: "killReload"
        description: App is killed, then reloaded to paused or suspended
      - id: "killReactivate"
        description: App is killed, reloaded, then activated

events:
  - name: onStateChanged
    description: |
      Subscribe to lifecycle state change notifications.
      The app/runtime remains in initializing until this subscribe call is made.
      Each notification carries exactly one state transition.
    since: "8.0.0"
    payload:
      type:
        $ref: "#/types/StateChangedEvent"
    examples:
      - description: App becoming active from paused
        payload:
          oldState: "paused"
          newState: "active"
---
