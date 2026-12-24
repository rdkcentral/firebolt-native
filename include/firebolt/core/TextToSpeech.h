/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2026 RDK Management.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>
#include <firebolt/common/subscriptions/UInt64Subscription.h>

namespace firebolt {
namespace core {
namespace texttospeech {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::UInt64Subscription;

// Primitive type definition
using FireboltString = std::string;

enum class TtsStatus {
    _0,  // OK
    _1,  // Fail
    _2,  // Not enabled
    _3,  // Invalid configuration
};

std::string TtsStatusToString(TtsStatus value);
TtsStatus TtsStatusFromString(const std::string& str);

enum class SpeechState {
    SPEECH_PENDING,  // Speech is pending
    SPEECH_IN_PROGRESS,  // Speech is in progress
    SPEECH_PAUSED,  // Speech is paused
    SPEECH_NOT_FOUND,  // Speech ID not found
};

std::string SpeechStateToString(SpeechState value);
SpeechState SpeechStateFromString(const std::string& str);

struct SpeakResult {
    uint64_t speechid;
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct StatusResult {
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct SpeechStateResult {
    SpeechState speechstate;
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct VoicesResult {
    std::vector<std::string> voices;
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct SpeakParams {
    std::string text;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct PauseParams {
    uint64_t speechid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct ResumeParams {
    uint64_t speechid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct CancelParams {
    uint64_t speechid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct GetSpeechStateParams {
    uint64_t speechid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct ListVoicesParams {
    std::optional<std::string> language;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};



// Custom operation types for struct results
class SpeakResultOperation {
public:
    explicit SpeakResultOperation(FireboltOperation op);
    ~SpeakResultOperation();

    SpeakResultOperation(const SpeakResultOperation&) = delete;
    SpeakResultOperation& operator=(const SpeakResultOperation&) = delete;

    SpeakResultOperation(SpeakResultOperation&&) noexcept = default;
    SpeakResultOperation& operator=(SpeakResultOperation&&) noexcept = default;

    SpeakResult Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const SpeakResult&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

class StatusResultOperation {
public:
    explicit StatusResultOperation(FireboltOperation op);
    ~StatusResultOperation();

    StatusResultOperation(const StatusResultOperation&) = delete;
    StatusResultOperation& operator=(const StatusResultOperation&) = delete;

    StatusResultOperation(StatusResultOperation&&) noexcept = default;
    StatusResultOperation& operator=(StatusResultOperation&&) noexcept = default;

    StatusResult Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const StatusResult&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

class SpeechStateResultOperation {
public:
    explicit SpeechStateResultOperation(FireboltOperation op);
    ~SpeechStateResultOperation();

    SpeechStateResultOperation(const SpeechStateResultOperation&) = delete;
    SpeechStateResultOperation& operator=(const SpeechStateResultOperation&) = delete;

    SpeechStateResultOperation(SpeechStateResultOperation&&) noexcept = default;
    SpeechStateResultOperation& operator=(SpeechStateResultOperation&&) noexcept = default;

    SpeechStateResult Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const SpeechStateResult&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

class VoicesResultOperation {
public:
    explicit VoicesResultOperation(FireboltOperation op);
    ~VoicesResultOperation();

    VoicesResultOperation(const VoicesResultOperation&) = delete;
    VoicesResultOperation& operator=(const VoicesResultOperation&) = delete;

    VoicesResultOperation(VoicesResultOperation&&) noexcept = default;
    VoicesResultOperation& operator=(VoicesResultOperation&&) noexcept = default;

    VoicesResult Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const VoicesResult&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

class ITextToSpeech {
public:
    virtual ~ITextToSpeech() = default;

    virtual SpeakResultOperation Speak(std::string text) = 0;

    virtual StatusResultOperation Pause(uint64_t speechid) = 0;

    virtual StatusResultOperation Resume(uint64_t speechid) = 0;

    virtual StatusResultOperation Cancel(uint64_t speechid) = 0;

    virtual SpeechStateResultOperation Getspeechstate(uint64_t speechid) = 0;

    virtual VoicesResultOperation Listvoices(std::optional<std::string> language = std::nullopt) = 0;

    virtual UInt64Subscription OnWillSpeak(std::function<void(uint64_t, bool)> listener) = 0;

    virtual UInt64Subscription OnSpeechStart(std::function<void(uint64_t, bool)> listener) = 0;

    virtual UInt64Subscription OnSpeechPause(std::function<void(uint64_t, bool)> listener) = 0;

    virtual UInt64Subscription OnSpeechResume(std::function<void(uint64_t, bool)> listener) = 0;

    virtual UInt64Subscription OnSpeechComplete(std::function<void(uint64_t, bool)> listener) = 0;

    virtual UInt64Subscription OnSpeechInterrupted(std::function<void(uint64_t, bool)> listener) = 0;

    virtual UInt64Subscription OnNetworkError(std::function<void(uint64_t, bool)> listener) = 0;

    virtual UInt64Subscription OnPlaybackError(std::function<void(uint64_t, bool)> listener) = 0;

};


class TextToSpeech : public ITextToSpeech {
public:
    explicit TextToSpeech(core::FireboltClient& client);

    ~TextToSpeech();

    SpeakResultOperation Speak(std::string text);

    StatusResultOperation Pause(uint64_t speechid);

    StatusResultOperation Resume(uint64_t speechid);

    StatusResultOperation Cancel(uint64_t speechid);

    SpeechStateResultOperation Getspeechstate(uint64_t speechid);

    VoicesResultOperation Listvoices(std::optional<std::string> language = std::nullopt);

    UInt64Subscription OnWillSpeak(std::function<void(uint64_t, bool)> listener) override;

    UInt64Subscription OnSpeechStart(std::function<void(uint64_t, bool)> listener) override;

    UInt64Subscription OnSpeechPause(std::function<void(uint64_t, bool)> listener) override;

    UInt64Subscription OnSpeechResume(std::function<void(uint64_t, bool)> listener) override;

    UInt64Subscription OnSpeechComplete(std::function<void(uint64_t, bool)> listener) override;

    UInt64Subscription OnSpeechInterrupted(std::function<void(uint64_t, bool)> listener) override;

    UInt64Subscription OnNetworkError(std::function<void(uint64_t, bool)> listener) override;

    UInt64Subscription OnPlaybackError(std::function<void(uint64_t, bool)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


ITextToSpeech& GetTextToSpeechHandle(core::FireboltClient& client);

} // namespace texttospeech
} // namespace core
} // namespace firebolt
