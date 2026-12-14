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
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltModel.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>

namespace firebolt {
namespace core {
namespace texttospeech {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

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

struct SpeakResult : public FireboltModel<SpeakResult> {
    uint64_t speechid;
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct StatusResult : public FireboltModel<StatusResult> {
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct SpeechStateResult : public FireboltModel<SpeechStateResult> {
    SpeechState speechstate;
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct VoicesResult : public FireboltModel<VoicesResult> {
    std::vector<std::string> voices;
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct SpeakParams : public FireboltModel<SpeakParams> {
    std::string text;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct PauseParams : public FireboltModel<PauseParams> {
    uint64_t speechid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct ResumeParams : public FireboltModel<ResumeParams> {
    uint64_t speechid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct CancelParams : public FireboltModel<CancelParams> {
    uint64_t speechid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct GetSpeechStateParams : public FireboltModel<GetSpeechStateParams> {
    uint64_t speechid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct ListVoicesParams : public FireboltModel<ListVoicesParams> {
    std::optional<std::string> language;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};


class ITextToSpeech {
public:
    virtual ~ITextToSpeech() = default;

    virtual FireboltOperation<SpeakResult> Speak(std::string text) = 0;

    virtual FireboltOperation<StatusResult> Pause(uint64_t speechid) = 0;

    virtual FireboltOperation<StatusResult> Resume(uint64_t speechid) = 0;

    virtual FireboltOperation<StatusResult> Cancel(uint64_t speechid) = 0;

    virtual FireboltOperation<SpeechStateResult> Getspeechstate(uint64_t speechid) = 0;

    virtual FireboltOperation<VoicesResult> Listvoices(std::optional<std::string> language = std::nullopt) = 0;

    virtual FireboltSubscription OnWillSpeak(std::function<void(const uint64_t&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnSpeechStart(std::function<void(const uint64_t&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnSpeechPause(std::function<void(const uint64_t&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnSpeechResume(std::function<void(const uint64_t&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnSpeechComplete(std::function<void(const uint64_t&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnSpeechInterrupted(std::function<void(const uint64_t&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnNetworkError(std::function<void(const uint64_t&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnPlaybackError(std::function<void(const uint64_t&, bool cancelled)> listener) = 0;

};


class TextToSpeech : public ITextToSpeech {
public:
    explicit TextToSpeech(core::FireboltClient& client);

    FireboltOperation<SpeakResult> Speak(std::string text) ;

    FireboltOperation<StatusResult> Pause(uint64_t speechid) ;

    FireboltOperation<StatusResult> Resume(uint64_t speechid) ;

    FireboltOperation<StatusResult> Cancel(uint64_t speechid) ;

    FireboltOperation<SpeechStateResult> Getspeechstate(uint64_t speechid) ;

    FireboltOperation<VoicesResult> Listvoices(std::optional<std::string> language = std::nullopt) ;

    FireboltSubscription OnWillSpeak(std::function<void(const uint64_t&, bool cancelled)> listener) override;

    FireboltSubscription OnSpeechStart(std::function<void(const uint64_t&, bool cancelled)> listener) override;

    FireboltSubscription OnSpeechPause(std::function<void(const uint64_t&, bool cancelled)> listener) override;

    FireboltSubscription OnSpeechResume(std::function<void(const uint64_t&, bool cancelled)> listener) override;

    FireboltSubscription OnSpeechComplete(std::function<void(const uint64_t&, bool cancelled)> listener) override;

    FireboltSubscription OnSpeechInterrupted(std::function<void(const uint64_t&, bool cancelled)> listener) override;

    FireboltSubscription OnNetworkError(std::function<void(const uint64_t&, bool cancelled)> listener) override;

    FireboltSubscription OnPlaybackError(std::function<void(const uint64_t&, bool cancelled)> listener) override;

protected:
    core::FireboltClient& m_client;

private:
};


ITextToSpeech& GetTextToSpeechHandle(core::FireboltClient& client);

} // namespace texttospeech
} // namespace core
} // namespace firebolt
