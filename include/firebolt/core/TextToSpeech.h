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

enum class SpeechState {
    SPEECH_PENDING,  // Speech is pending
    SPEECH_IN_PROGRESS,  // Speech is in progress
    SPEECH_PAUSED,  // Speech is paused
    SPEECH_NOT_FOUND,  // Speech ID not found
};

inline static std::string TtsStatusToString(TtsStatus value) {
    switch (value) {
        case TtsStatus::_0: return "0";
        case TtsStatus::_1: return "1";
        case TtsStatus::_2: return "2";
        case TtsStatus::_3: return "3";
    }
    return "0";  // default
}

inline static TtsStatus TtsStatusFromString(const std::string& str) {
    if (str == "0") return TtsStatus::_0;
    if (str == "1") return TtsStatus::_1;
    if (str == "2") return TtsStatus::_2;
    if (str == "3") return TtsStatus::_3;
    return TtsStatus::_0;  // default
}

inline static std::string SpeechStateToString(SpeechState value) {
    switch (value) {
        case SpeechState::SPEECH_PENDING: return "SPEECH_PENDING";
        case SpeechState::SPEECH_IN_PROGRESS: return "SPEECH_IN_PROGRESS";
        case SpeechState::SPEECH_PAUSED: return "SPEECH_PAUSED";
        case SpeechState::SPEECH_NOT_FOUND: return "SPEECH_NOT_FOUND";
    }
    return "SPEECH_PENDING";  // default
}

inline static SpeechState SpeechStateFromString(const std::string& str) {
    if (str == "SPEECH_PENDING") return SpeechState::SPEECH_PENDING;
    if (str == "SPEECH_IN_PROGRESS") return SpeechState::SPEECH_IN_PROGRESS;
    if (str == "SPEECH_PAUSED") return SpeechState::SPEECH_PAUSED;
    if (str == "SPEECH_NOT_FOUND") return SpeechState::SPEECH_NOT_FOUND;
    return SpeechState::SPEECH_PENDING;  // default
}

struct SpeakResult : public FireboltModel<SpeakResult> {
    uint64_t speechid;
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("speechid", speechid);
        object.set<std::string>("status", TtsStatusToString(status));
        object.set<bool>("success", success);
    }

    void read(const FireboltObject& object) {
        if (object.has("speechid")) {
            speechid = object.get<uint64_t>("speechid");
        }
        if (object.has("status")) {
            status = TtsStatusFromString(object.get<std::string>("status"));
        }
        if (object.has("success")) {
            success = object.get<bool>("success");
        }
    }
};

struct StatusResult : public FireboltModel<StatusResult> {
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const {
        object.set<std::string>("status", TtsStatusToString(status));
        object.set<bool>("success", success);
    }

    void read(const FireboltObject& object) {
        if (object.has("status")) {
            status = TtsStatusFromString(object.get<std::string>("status"));
        }
        if (object.has("success")) {
            success = object.get<bool>("success");
        }
    }
};

struct SpeechStateResult : public FireboltModel<SpeechStateResult> {
    SpeechState speechstate;
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const {
        object.set<std::string>("speechstate", SpeechStateToString(speechstate));
        object.set<std::string>("status", TtsStatusToString(status));
        object.set<bool>("success", success);
    }

    void read(const FireboltObject& object) {
        if (object.has("speechstate")) {
            speechstate = SpeechStateFromString(object.get<std::string>("speechstate"));
        }
        if (object.has("status")) {
            status = TtsStatusFromString(object.get<std::string>("status"));
        }
        if (object.has("success")) {
            success = object.get<bool>("success");
        }
    }
};

struct VoicesResult : public FireboltModel<VoicesResult> {
    std::vector<std::string> voices;
    TtsStatus status;
    bool success;

    void write(FireboltObject& object) const {
        object.set<std::vector<std::string>>("voices", voices);
        object.set<std::string>("status", TtsStatusToString(status));
        object.set<bool>("success", success);
    }

    void read(const FireboltObject& object) {
        if (object.has("voices")) {
            voices = object.get<std::vector<std::string>>("voices");
        }
        if (object.has("status")) {
            status = TtsStatusFromString(object.get<std::string>("status"));
        }
        if (object.has("success")) {
            success = object.get<bool>("success");
        }
    }
};

struct SpeakParams {
    std::string text;

    void write(FireboltObject& object) const {
        object.set<std::string>("text", text);
    }

    void read(const FireboltObject& object) {
        if (object.has("text")) {
            text = object.get<std::string>("text");
        }
    }
};
struct PauseParams {
    uint64_t speechid;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("speechid", speechid);
    }

    void read(const FireboltObject& object) {
        if (object.has("speechid")) {
            speechid = object.get<uint64_t>("speechid");
        }
    }
};
struct ResumeParams {
    uint64_t speechid;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("speechid", speechid);
    }

    void read(const FireboltObject& object) {
        if (object.has("speechid")) {
            speechid = object.get<uint64_t>("speechid");
        }
    }
};
struct CancelParams {
    uint64_t speechid;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("speechid", speechid);
    }

    void read(const FireboltObject& object) {
        if (object.has("speechid")) {
            speechid = object.get<uint64_t>("speechid");
        }
    }
};
struct GetSpeechStateParams {
    uint64_t speechid;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("speechid", speechid);
    }

    void read(const FireboltObject& object) {
        if (object.has("speechid")) {
            speechid = object.get<uint64_t>("speechid");
        }
    }
};
struct ListVoicesParams {
    std::optional<std::string> language;

    void write(FireboltObject& object) const {
        if (language.has_value()) {
            object.set<std::string>("language", language.value());
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("language")) {
            language = object.get<std::string>("language");
        }
    }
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
    explicit TextToSpeech(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<SpeakResult> Speak(std::string text) override
    {
        SpeakParams params;
        params.text = text;
        FireboltObject request;
        params.write(request);
        return m_client.Send<SpeakResult>("texttospeech.speak", request);
    }

    FireboltOperation<StatusResult> Pause(uint64_t speechid) override
    {
        PauseParams params;
        params.speechid = speechid;
        FireboltObject request;
        params.write(request);
        return m_client.Send<StatusResult>("texttospeech.pause", request);
    }

    FireboltOperation<StatusResult> Resume(uint64_t speechid) override
    {
        ResumeParams params;
        params.speechid = speechid;
        FireboltObject request;
        params.write(request);
        return m_client.Send<StatusResult>("texttospeech.resume", request);
    }

    FireboltOperation<StatusResult> Cancel(uint64_t speechid) override
    {
        CancelParams params;
        params.speechid = speechid;
        FireboltObject request;
        params.write(request);
        return m_client.Send<StatusResult>("texttospeech.cancel", request);
    }

    FireboltOperation<SpeechStateResult> Getspeechstate(uint64_t speechid) override
    {
        GetSpeechStateParams params;
        params.speechid = speechid;
        FireboltObject request;
        params.write(request);
        return m_client.Send<SpeechStateResult>("texttospeech.getSpeechState", request);
    }

    FireboltOperation<VoicesResult> Listvoices(std::optional<std::string> language = std::nullopt) override
    {
        ListVoicesParams params;
        params.language = language;
        FireboltObject request;
        params.write(request);
        return m_client.Send<VoicesResult>("texttospeech.listVoices", request);
    }

    FireboltSubscription OnWillSpeak(std::function<void(const uint64_t&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<uint64_t>("texttospeech.onWillSpeak", [listener](const uint64_t& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnSpeechStart(std::function<void(const uint64_t&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<uint64_t>("texttospeech.onSpeechStart", [listener](const uint64_t& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnSpeechPause(std::function<void(const uint64_t&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<uint64_t>("texttospeech.onSpeechPause", [listener](const uint64_t& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnSpeechResume(std::function<void(const uint64_t&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<uint64_t>("texttospeech.onSpeechResume", [listener](const uint64_t& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnSpeechComplete(std::function<void(const uint64_t&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<uint64_t>("texttospeech.onSpeechComplete", [listener](const uint64_t& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnSpeechInterrupted(std::function<void(const uint64_t&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<uint64_t>("texttospeech.onSpeechInterrupted", [listener](const uint64_t& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnNetworkError(std::function<void(const uint64_t&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<uint64_t>("texttospeech.onNetworkError", [listener](const uint64_t& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnPlaybackError(std::function<void(const uint64_t&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<uint64_t>("texttospeech.onPlaybackError", [listener](const uint64_t& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

private:
    core::FireboltClient& m_client;
};

inline ITextToSpeech& TextToSpeechInterface(core::FireboltClient& client)
{
    return client.GetInterface<TextToSpeech>();
}

} // namespace texttospeech
} // namespace core
} // namespace firebolt
