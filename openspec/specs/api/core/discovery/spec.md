---
module: Discovery
baseline: V1
version: "9.0"
platform: both
stability: stable
description: |
  Allows apps to signal content consumption events back to the platform.
  The platform uses these signals for recommendations, parental controls,
  and watch history.

types:
  - name: EntityType
    kind: enum
    version: V2
    description: |
      Type of entity being reported - either a linear channel or VOD program.
    values:
      - id: "channel"
        description: Linear channel entity
      - id: "program"
        description: VOD program entity (default)

actions:
  - name: watched
    version: V2
    description: |
      Notify the platform that content has been partially or completely watched.
      watchedOn must be ISO 8601 UTC: "YYYY-MM-DDThh:mm:ss.sssZ"
      agePolicy is set by the app to classify the content being reported.
      Valid agePolicy values: "app:adult", "app:child", "app:teen"
    since: "8.0.0"
    params:
      - name: entityId
        type: string
        required: true
        description: Platform entity ID of the content being reported
      - name: entityType
        type:
          $ref: "#/types/EntityType"
        required: false
        version: V2
        description: |
          Type of entity being reported. Default is program.
          Valid values: "channel" (linear channel), "program" (VOD asset).
      - name: progress
        type: double
        required: false
        description: |
          Playback progress. For VOD content: value from 0 to 0.99.
          For live content: number of seconds watched.
      - name: completed
        type: bool
        required: false
        description: True if the content was watched to completion
      - name: watchedOn
        type: string
        format: date-time
        required: false
        description: ISO 8601 UTC timestamp in format "YYYY-MM-DDThh:mm:ss.sssZ"
      - name: agePolicy
        type:
          $ref: "shared:AgePolicy"
        required: false
        description: |
          Age policy applied by the app to this content.
          Valid values: "app:adult", "app:child", "app:teen"
    result: null
    examples:
      - description: Report partial watch with adult age policy
        params:
          entityId: "entity-12345"
          progress: 0.75
          completed: false
          watchedOn: "2026-05-27T14:30:00.000Z"
          agePolicy: "app:adult"
        result: null
---
