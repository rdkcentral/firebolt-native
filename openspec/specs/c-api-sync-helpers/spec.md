# C API Sync Helpers Specification

## Purpose

Provides utilities and documented patterns for synchronous blocking behavior and user_data context management in the C API, enabling developers to work with async callbacks using familiar blocking patterns.

## Requirements

### Requirement: Sync context provides blocking wrapper for async callbacks
The system SHALL provide a documented `SyncContext` pattern that uses `condition_variable` and `mutex` to block on async callback completion.

#### Scenario: Successful async callback with blocking
- **WHEN** caller uses SyncContext to block on an async operation
- **THEN** system blocks until callback sets done flag
- **AND** system notifies condition variable on callback completion
- **AND** caller can access result after wait completes

#### Scenario: Async callback timeout
- **WHEN** callback does not complete within timeout period
- **THEN** system returns false from wait_for
- **AND** caller can detect timeout and handle error

#### Scenario: Async callback error
- **WHEN** callback receives an error
- **THEN** system stores error in SyncContext
- **AND** caller can access error after wait completes

### Requirement: User_data parameter passes arbitrary context to callbacks
The system SHALL document the `user_data` parameter as an opaque pointer that is passed unchanged from the calling function to the callback.

#### Scenario: Blocking wrapper context
- **WHEN** caller passes pointer to SyncContext as user_data
- **THEN** callback receives the same pointer
- **AND** callback can cast back to SyncContext type
- **AND** callback can set done flag and notify condition variable

#### Scenario: Request correlation context
- **WHEN** caller passes pointer to request context struct as user_data
- **THEN** callback receives the same pointer
- **AND** callback can access request ID and correlate response

#### Scenario: Object context
- **WHEN** C++ caller passes this pointer as user_data
- **THEN** callback receives the same pointer
- **AND** callback can access object state in callback

#### Scenario: Null context
- **WHEN** caller passes NULL as user_data
- **THEN** callback receives NULL
- **AND** callback must handle NULL gracefully

### Requirement: Documentation includes user_data usage patterns
The system SHALL document common `user_data` usage patterns in the C API README and header comments.

#### Scenario: Documentation describes blocking wrapper pattern
- **WHEN** developer reads C API documentation
- **THEN** documentation shows SyncContext pattern for blocking
- **AND** documentation includes code example

#### Scenario: Documentation describes request correlation pattern
- **WHEN** developer reads C API documentation
- **THEN** documentation shows how to correlate requests using user_data
- **AND** documentation includes code example

#### Scenario: Documentation describes object context pattern
- **WHEN** developer reads C API documentation
- **THEN** documentation shows how to pass object context via user_data
- **AND** documentation includes code example

### Requirement: Sync context utility is thread-safe
The system SHALL ensure SyncContext pattern uses mutex-protected access to shared state.

#### Scenario: Concurrent access to SyncContext
- **WHEN** callback sets done flag under mutex lock
- **THEN** wait thread checks done flag under mutex lock
- **AND** condition variable ensures proper synchronization
- **AND** no race condition occurs
