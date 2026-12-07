---
module: TextToSpeech
version: "9.0"
platform: native
stability: deprecated
description: |
  Provides text-to-speech synthesis functionality.

  **DEPRECATED**: This module is deprecated in Firebolt 9.0 and will be removed in Firebolt 10.0.
  Use SpeechSynthesis module instead for all new implementations.

  This module provides legacy text-to-speech capabilities. Apps should migrate to
  the SpeechSynthesis module which provides a more modern API with better event handling
  and voice management.

actions:
  - name: speak
    description: |
      Speak the utterance immediately. Any ongoing speech is interrupted.
      Text argument is either plain text or a well-formed SSML document.
      TTS_Status (not success attribute) to be used by caller to indicate success of call.
      0 OK, 1 Fail, 2 not enabled, 3 invalid configuration.
      Raises onSpeechInterrupted if speaking is interrupted.
    since: "8.0.0"
    params:
      - name: text
        type: string
        required: true
        description: Plain text or well-formed SSML document
    result:
      $ref: "#/types/SpeakResult"
    examples:
      - description: Speak text
        params:
          text: "Hello world"
        result:
          speechid: 1
          status: 0
          success: true

  - name: pause
    description: |
      Pauses the utterance.
      Raises onSpeechPause if ongoing speech is paused.
      Does nothing if utterance is already paused.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
        description: Utterance ID to pause
    result:
      $ref: "#/types/StatusResult"
    examples:
      - description: Pause utterance
        params:
          speechid: 1
        result:
          status: 0
          success: true

  - name: resume
    description: |
      Continue the paused utterance.
      Raises onSpeechResume if paused speech is resumed.
      Does nothing if the utterance is not paused.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
        description: Utterance ID to resume
    result:
      $ref: "#/types/StatusResult"
    examples:
      - description: Resume utterance
        params:
          speechid: 1
        result:
          status: 0
          success: true

  - name: cancel
    description: |
      Stop speaking if utterance is currently being spoken.
      Raises onSpeechInterrupted if speaking was interrupted.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
        description: Utterance ID to cancel
    result:
      $ref: "#/types/StatusResult"
    examples:
      - description: Cancel utterance
        params:
          speechid: 1
        result:
          status: 0
          success: true

  - name: getSpeechState
    description: Returns the state of the utterance.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
        description: Utterance ID to query
    result:
      $ref: "#/types/SpeechStateResult"
    examples:
      - description: Get speech state
        params:
          speechid: 1
        result:
          speechstate: "SPEECH_IN_PROGRESS"
          status: 0
          success: true

  - name: listVoices
    description: |
      Returns the list of available voices as human-readable strings,
      e.g. "ava", "amelie", "angelica".
    since: "8.0.0"
    params:
      - name: language
        type: string
        required: false
        description: Language in BCP 47 format to filter voices
    result:
      $ref: "#/types/VoicesResult"
    examples:
      - description: List available voices
        params:
          language: "en-US"
        result:
          voices:
            - "Alex"
            - "Samantha"
          status: 0
          success: true

properties:
  - name: intent
    description: |
      Returns the intent that was most recently received from the platform.
      Getter is typically called by an app after transitioning to the active lifecycle state.
    since: "9.0.0"
    result:
      $ref: "#/types/IntentPayload"
    examples:
      - description: Recent intent received
        result:
          intentId: 1
          intent:
            action: "play"

events:
  - name: onWillSpeak
    description: Text to speech conversion is about to start.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
    examples:
      - description: About to speak
        params:
          speechid: 1

  - name: onSpeechStart
    description: Utterance is about to be spoken.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
    examples:
      - description: Starting to speak
        params:
          speechid: 1

  - name: onSpeechPause
    description: Ongoing speech was paused.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
    examples:
      - description: Speech paused
        params:
          speechid: 1

  - name: onSpeechResume
    description: Paused speech was resumed.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
    examples:
      - description: Speech resumed
        params:
          speechid: 1

  - name: onSpeechComplete
    description: Speech completed successfully.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
    examples:
      - description: Speech completed
        params:
          speechid: 1

  - name: onSpeechInterrupted
    description: Speech was stopped, due to another call to speak or cancel.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
    examples:
      - description: Speech interrupted
        params:
          speechid: 1

  - name: onNetworkError
    description: Utterance failed due to network.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
    examples:
      - description: Network error
        params:
          speechid: 1

  - name: onPlaybackError
    description: Utterance failed during playback.
    since: "8.0.0"
    params:
      - name: speechid
        type: unsigned
        required: true
    examples:
      - description: Playback error
        params:
          speechid: 1

types:
  - name: TtsStatus
    kind: enum
    description: TTS operation status codes.
    values:
      - id: "0"
        description: OK
      - id: "1"
        description: Fail
      - id: "2"
        description: Not enabled
      - id: "3"
        description: Invalid configuration

  - name: SpeechState
    kind: enum
    description: Speech state of an utterance.
    values:
      - id: "SPEECH_PENDING"
        description: Speech is pending
      - id: "SPEECH_IN_PROGRESS"
        description: Speech is in progress
      - id: "SPEECH_PAUSED"
        description: Speech is paused
      - id: "SPEECH_NOT_FOUND"
        description: Speech ID not found

  - name: SpeakResult
    kind: object
    description: Result from speak operation.
    properties:
      - name: speechid
        type: unsigned
        required: true
        description: Generated speech ID
      - name: status
        type:
          $ref: "#/types/TtsStatus"
        required: true
        description: TTS status code
      - name: success
        type: bool
        required: true
        description: Whether operation succeeded

  - name: StatusResult
    kind: object
    description: Result from status operations (pause, resume, cancel).
    properties:
      - name: status
        type:
          $ref: "#/types/TtsStatus"
        required: true
        description: TTS status code
      - name: success
        type: bool
        required: true
        description: Whether operation succeeded

  - name: SpeechStateResult
    kind: object
    description: Result from getSpeechState operation.
    properties:
      - name: speechstate
        type:
          $ref: "#/types/SpeechState"
        required: true
        description: Current speech state
      - name: status
        type:
          $ref: "#/types/TtsStatus"
        required: true
        description: TTS status code
      - name: success
        type: bool
        required: true
        description: Whether operation succeeded

  - name: VoicesResult
    kind: object
    description: Result from listVoices operation.
    properties:
      - name: voices
        type: array
        items: string
        required: true
        description: List of available voice names
      - name: status
        type:
          $ref: "#/types/TtsStatus"
        required: true
        description: TTS status code
      - name: success
        type: bool
        required: true
        description: Whether operation succeeded
---
