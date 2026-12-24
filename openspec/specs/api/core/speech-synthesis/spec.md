---
module: SpeechSynthesis
baseline: V1
version: "9.0"
platform: native
stability: stable
description: |
  Provides access to the system speech synthesis engine.
  Apps can synthesize speech, control playback, and receive event notifications.

actions:
  - name: voices
    description: |
      Returns a list of available voices. An empty list is returned if a speech
      synthesis engine is not available, or the engine rejected the request.
      A particular voice can be repeated in the list, and a language can be repeated.
      At most one voice is the default for each language.
    since: "9.0.0"
    result:
      type: array
      items:
        $ref: "#/types/Voice"
      description: Unordered list of available voices
    examples:
      - description: Available voices
        result:
          - name: "Alex"
            lang: "en-US"
            isDefault: true
          - name: "Samantha"
            lang: "en-US"
            isDefault: false

  - name: speak
    description: |
      Requests the system to speak an utterance. Returns an utteranceId if the request
      is accepted, otherwise an error is returned. A successful new request is processed
      asynchronously: any utterance that is currently being spoken is interrupted and
      notified by onUtteranceEvent(interrupted), and events for the new request are
      raised using onUtteranceEvent.
    since: "9.0.0"
    params:
      - name: text
        type: string
        required: true
        description: Plain text or well-formed SSML document
      - name: lang
        type: string
        required: false
        description: Language of the text in BCP 47 format
      - name: voice
        type: string
        required: false
        description: Voice name as returned by voices method
      - name: volume
        type: double
        required: false
        minimum: 0
        maximum: 1
        description: Speaking volume (0 lowest, 1 highest)
      - name: rate
        type: double
        required: false
        minimum: 0.1
        maximum: 10
        description: Speaking rate (0.1 slowest, 10 fastest, 1 normal)
      - name: pitch
        type: double
        required: false
        minimum: 0
        maximum: 2
        description: Speaking pitch (0 lowest, 2 highest, 1 normal)
      - name: pii
        type: bool
        required: false
        description: True if text contains PII (restricts logging/telemetry)
    result:
      type: unsigned
      description: Utterance ID for tracking
    examples:
      - description: Speak plain text
        params:
          text: "Hello world"
          lang: "en-US"
        result: 1

  - name: cancel
    description: |
      Stop the utterance. If playing, audio is stopped. If synthesizing or paused,
      the utterance will not be played. Raises onUtteranceEvent(interrupted) if the
      utterance was synthesizing, playing or paused. Returns without error in all
      utterance states, or if the utterance has finished.
    since: "9.0.0"
    params:
      - name: utteranceId
        type: unsigned
        required: true
        description: Utterance ID to cancel
    result: null
    examples:
      - description: Cancel utterance
        params:
          utteranceId: 1
        result: null

  - name: pause
    description: |
      Pause the utterance. If playing, audio is stopped. If the utterance was synthesizing,
      playback will be prevented. Raises onUtteranceEvent(paused) if the utterance was
      synthesizing or playing. Returns without error in all utterance states, or if
      the utterance has finished.
    since: "9.0.0"
    params:
      - name: utteranceId
        type: unsigned
        required: true
        description: Utterance ID to pause
    result: null
    examples:
      - description: Pause utterance
        params:
          utteranceId: 1
        result: null

  - name: resume
    description: |
      Resume an utterance. If paused, audio is resumed. If synthesizing the utterance
      will be played. If playing no action is taken. Raises onUtteranceEvent(resumed)
      if the utterance had previously been paused while playing. Returns without error
      in all utterance states, or if the utterance has finished.
    since: "9.0.0"
    params:
      - name: utteranceId
        type: unsigned
        required: true
        description: Utterance ID to resume
    result: null
    examples:
      - description: Resume utterance
        params:
          utteranceId: 1
        result: null

events:
  - name: onUtteranceEvent
    description: |
      Notifies events related to an utterance. Progress events include synthesisStarting,
      playbackStarting, paused, resumed, completed. Failure events include networkFailed,
      synthesisFailed, playbackFailed. Interrupted event occurs when stopped by speak or cancel.
    since: "9.0.0"
    params: []
    payload:
      type: object
      properties:
        - name: utteranceId
          type: unsigned
          required: true
          description: Utterance ID
        - name: event
          type:
            $ref: "#/types/UtteranceEvent"
          required: true
          description: Event type
    examples:
      - description: Utterance started playing
        params:
          utteranceId: 1
          event: "playbackStarting"

types:
  - name: Voice
    kind: object
    description: Available speech synthesis voice.
    properties:
      - name: name
        type: string
        required: true
        description: Human-readable voice name
      - name: lang
        type: string
        required: true
        description: Language in BCP 47 format
      - name: default
        type: bool
        required: true
        description: True if this is the default voice for the language

  - name: UtteranceEvent
    kind: enum
    description: Utterance event type.
    values:
      - id: "synthesisStarting"
        description: Text to audio conversion is being started
      - id: "playbackStarting"
        description: Audio playback is being started
      - id: "paused"
        description: Utterance has been paused while playing
      - id: "resumed"
        description: Paused utterance has resumed playing
      - id: "completed"
        description: Utterance has completed successfully
      - id: "interrupted"
        description: Utterance stopped by speak or cancel call
      - id: "networkFailed"
        description: System unable to contact voice synthesis backend
      - id: "synthesisFailed"
        description: System unable to synthesize utterance
      - id: "playbackFailed"
        description: System unable to play utterance
---
