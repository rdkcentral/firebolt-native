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

#include "firebolt/core/TextToSpeech.h"

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace core {
namespace texttospeech {

using common::FireboltObject;

std::string TtsStatusToString(TtsStatus value) {
    switch (value) {
        case TtsStatus::_0: return "0";
        case TtsStatus::_1: return "1";
        case TtsStatus::_2: return "2";
        case TtsStatus::_3: return "3";
    }
    return "0";  // default
}

int TtsStatusToInt(TtsStatus value) {
    switch (value) {
        case TtsStatus::_0: return 0;
        case TtsStatus::_1: return 1;
        case TtsStatus::_2: return 2;
        case TtsStatus::_3: return 3;
    }
    return 0;  // default
}

TtsStatus TtsStatusFromInt(int num) {
    if (num == 0) return TtsStatus::_0;
    if (num == 1) return TtsStatus::_1;
    if (num == 2) return TtsStatus::_2;
    if (num == 3) return TtsStatus::_3;
    return TtsStatus::_0;  // default
}

std::string SpeechStateToString(SpeechState value) {
    switch (value) {
        case SpeechState::SPEECH_PENDING: return "SPEECH_PENDING";
        case SpeechState::SPEECH_IN_PROGRESS: return "SPEECH_IN_PROGRESS";
        case SpeechState::SPEECH_PAUSED: return "SPEECH_PAUSED";
        case SpeechState::SPEECH_NOT_FOUND: return "SPEECH_NOT_FOUND";
    }
    return "SPEECH_PENDING";  // default
}

SpeechState SpeechStateFromString(const std::string& str) {
    if (str == "SPEECH_PENDING") return SpeechState::SPEECH_PENDING;
    if (str == "SPEECH_IN_PROGRESS") return SpeechState::SPEECH_IN_PROGRESS;
    if (str == "SPEECH_PAUSED") return SpeechState::SPEECH_PAUSED;
    if (str == "SPEECH_NOT_FOUND") return SpeechState::SPEECH_NOT_FOUND;
    return SpeechState::SPEECH_PENDING;  // default
}

void SpeakResult::write(FireboltObject& object) const {
    object.set<uint64_t>("speechid", speechid);
    object.set<int>("status", TtsStatusToInt(status));
    object.set<bool>("success", success);
}

void SpeakResult::read(const FireboltObject& object) {
    if (object.has("speechid")) {
        speechid = object.get<uint64_t>("speechid");
    }
    if (object.has("status")) {
        status = TtsStatusFromInt(object.get<int>("status"));
    }
    if (object.has("success")) {
        success = object.get<bool>("success");
    }
}

void StatusResult::write(FireboltObject& object) const {
    object.set<int>("status", TtsStatusToInt(status));
    object.set<bool>("success", success);
}

void StatusResult::read(const FireboltObject& object) {
    if (object.has("status")) {
        status = TtsStatusFromInt(object.get<int>("status"));
    }
    if (object.has("success")) {
        success = object.get<bool>("success");
    }
}

void SpeechStateResult::write(FireboltObject& object) const {
    object.set<std::string>("speechstate", SpeechStateToString(speechstate));
    object.set<int>("status", TtsStatusToInt(status));
    object.set<bool>("success", success);
}

void SpeechStateResult::read(const FireboltObject& object) {
    if (object.has("speechstate")) {
        speechstate = SpeechStateFromString(object.get<std::string>("speechstate"));
    }
    if (object.has("status")) {
        status = TtsStatusFromInt(object.get<int>("status"));
    }
    if (object.has("success")) {
        success = object.get<bool>("success");
    }
}

void VoicesResult::write(FireboltObject& object) const {
    object.set<std::vector<std::string>>("voices", voices);
    object.set<int>("status", TtsStatusToInt(status));
    object.set<bool>("success", success);
}

void VoicesResult::read(const FireboltObject& object) {
    if (object.has("voices")) {
        voices = object.get<std::vector<std::string>>("voices");
    }
    if (object.has("status")) {
        status = TtsStatusFromInt(object.get<int>("status"));
    }
    if (object.has("success")) {
        success = object.get<bool>("success");
    }
}

void firebolt::core::texttospeech::SpeakParams::write(FireboltObject& object) const {
    object.set<std::string>("text", text);
}

void firebolt::core::texttospeech::SpeakParams::read(const FireboltObject& object) {
    if (object.has("text")) {
        text = object.get<std::string>("text");
    }
}
void firebolt::core::texttospeech::PauseParams::write(FireboltObject& object) const {
    object.set<uint64_t>("speechid", speechid);
}

void firebolt::core::texttospeech::PauseParams::read(const FireboltObject& object) {
    if (object.has("speechid")) {
        speechid = object.get<uint64_t>("speechid");
    }
}
void firebolt::core::texttospeech::ResumeParams::write(FireboltObject& object) const {
    object.set<uint64_t>("speechid", speechid);
}

void firebolt::core::texttospeech::ResumeParams::read(const FireboltObject& object) {
    if (object.has("speechid")) {
        speechid = object.get<uint64_t>("speechid");
    }
}
void firebolt::core::texttospeech::CancelParams::write(FireboltObject& object) const {
    object.set<uint64_t>("speechid", speechid);
}

void firebolt::core::texttospeech::CancelParams::read(const FireboltObject& object) {
    if (object.has("speechid")) {
        speechid = object.get<uint64_t>("speechid");
    }
}
void firebolt::core::texttospeech::GetSpeechStateParams::write(FireboltObject& object) const {
    object.set<uint64_t>("speechid", speechid);
}

void firebolt::core::texttospeech::GetSpeechStateParams::read(const FireboltObject& object) {
    if (object.has("speechid")) {
        speechid = object.get<uint64_t>("speechid");
    }
}
void firebolt::core::texttospeech::ListVoicesParams::write(FireboltObject& object) const {
    if (language.has_value()) {
        object.set<std::string>("language", language.value());
    }
}

void firebolt::core::texttospeech::ListVoicesParams::read(const FireboltObject& object) {
    if (object.has("language")) {
        language = object.get<std::string>("language");
    }
}



firebolt::core::texttospeech::TextToSpeech::TextToSpeech(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<SpeakResult> firebolt::core::texttospeech::TextToSpeech::Speak(std::string text)
{
    FireboltObject request;
    request.set<std::string>("text", text);
    return m_client.Send<SpeakResult>("texttospeech.speak", request);
}

FireboltOperation<StatusResult> firebolt::core::texttospeech::TextToSpeech::Pause(uint64_t speechid)
{
    FireboltObject request;
    request.set<uint64_t>("speechid", speechid);
    return m_client.Send<StatusResult>("texttospeech.pause", request);
}

FireboltOperation<StatusResult> firebolt::core::texttospeech::TextToSpeech::Resume(uint64_t speechid)
{
    FireboltObject request;
    request.set<uint64_t>("speechid", speechid);
    return m_client.Send<StatusResult>("texttospeech.resume", request);
}

FireboltOperation<StatusResult> firebolt::core::texttospeech::TextToSpeech::Cancel(uint64_t speechid)
{
    FireboltObject request;
    request.set<uint64_t>("speechid", speechid);
    return m_client.Send<StatusResult>("texttospeech.cancel", request);
}

FireboltOperation<SpeechStateResult> firebolt::core::texttospeech::TextToSpeech::Getspeechstate(uint64_t speechid)
{
    FireboltObject request;
    request.set<uint64_t>("speechid", speechid);
    return m_client.Send<SpeechStateResult>("texttospeech.getSpeechState", request);
}

FireboltOperation<VoicesResult> firebolt::core::texttospeech::TextToSpeech::Listvoices(std::optional<std::string> language)
{
    FireboltObject request;
    if (language.has_value()) {
        request.set<std::string>("language", language.value());
    }
    return m_client.Send<VoicesResult>("texttospeech.listVoices", request);
}

FireboltSubscription firebolt::core::texttospeech::TextToSpeech::OnWillSpeak(std::function<void(const uint64_t&, bool cancelled)> listener)
{
    return m_client.Subscribe<uint64_t>("texttospeech.onWillSpeak", [listener](const uint64_t& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::texttospeech::TextToSpeech::OnSpeechStart(std::function<void(const uint64_t&, bool cancelled)> listener)
{
    return m_client.Subscribe<uint64_t>("texttospeech.onSpeechStart", [listener](const uint64_t& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::texttospeech::TextToSpeech::OnSpeechPause(std::function<void(const uint64_t&, bool cancelled)> listener)
{
    return m_client.Subscribe<uint64_t>("texttospeech.onSpeechPause", [listener](const uint64_t& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::texttospeech::TextToSpeech::OnSpeechResume(std::function<void(const uint64_t&, bool cancelled)> listener)
{
    return m_client.Subscribe<uint64_t>("texttospeech.onSpeechResume", [listener](const uint64_t& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::texttospeech::TextToSpeech::OnSpeechComplete(std::function<void(const uint64_t&, bool cancelled)> listener)
{
    return m_client.Subscribe<uint64_t>("texttospeech.onSpeechComplete", [listener](const uint64_t& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::texttospeech::TextToSpeech::OnSpeechInterrupted(std::function<void(const uint64_t&, bool cancelled)> listener)
{
    return m_client.Subscribe<uint64_t>("texttospeech.onSpeechInterrupted", [listener](const uint64_t& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::texttospeech::TextToSpeech::OnNetworkError(std::function<void(const uint64_t&, bool cancelled)> listener)
{
    return m_client.Subscribe<uint64_t>("texttospeech.onNetworkError", [listener](const uint64_t& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::texttospeech::TextToSpeech::OnPlaybackError(std::function<void(const uint64_t&, bool cancelled)> listener)
{
    return m_client.Subscribe<uint64_t>("texttospeech.onPlaybackError", [listener](const uint64_t& value, bool cancelled) {
        listener(value, cancelled);
    });
}

ITextToSpeech& GetTextToSpeechHandle(core::FireboltClient& client)
{
    return static_cast<ITextToSpeech&>(client.GetInterface<TextToSpeech>());
}


} // namespace texttospeech
} // namespace core
} // namespace firebolt
