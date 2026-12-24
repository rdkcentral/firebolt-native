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
#include <firebolt/common/detail/Payload.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/subscriptions/UInt64Subscription.h>

namespace firebolt {
namespace core {
namespace texttospeech {

using common::FireboltObject;
using common::FireboltOperation;
using common::UInt64Subscription;


// SpeakResultOperation implementation
struct SpeakResultOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    SpeakResult parseSpeakResult(const std::string& json) const {
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        SpeakResult result{};
        result.read(obj);
        return result;
    }
};

SpeakResultOperation::SpeakResultOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

SpeakResultOperation::~SpeakResultOperation() = default;

SpeakResult SpeakResultOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseSpeakResult(json);
}

void SpeakResultOperation::Then(std::function<void(const SpeakResult&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseSpeakResult(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void SpeakResultOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// StatusResultOperation implementation
struct StatusResultOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    StatusResult parseStatusResult(const std::string& json) const {
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        StatusResult result{};
        result.read(obj);
        return result;
    }
};

StatusResultOperation::StatusResultOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

StatusResultOperation::~StatusResultOperation() = default;

StatusResult StatusResultOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseStatusResult(json);
}

void StatusResultOperation::Then(std::function<void(const StatusResult&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseStatusResult(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void StatusResultOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// SpeechStateResultOperation implementation
struct SpeechStateResultOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    SpeechStateResult parseSpeechStateResult(const std::string& json) const {
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        SpeechStateResult result{};
        result.read(obj);
        return result;
    }
};

SpeechStateResultOperation::SpeechStateResultOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

SpeechStateResultOperation::~SpeechStateResultOperation() = default;

SpeechStateResult SpeechStateResultOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseSpeechStateResult(json);
}

void SpeechStateResultOperation::Then(std::function<void(const SpeechStateResult&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseSpeechStateResult(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void SpeechStateResultOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// VoicesResultOperation implementation
struct VoicesResultOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    VoicesResult parseVoicesResult(const std::string& json) const {
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        VoicesResult result{};
        result.read(obj);
        return result;
    }
};

VoicesResultOperation::VoicesResultOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

VoicesResultOperation::~VoicesResultOperation() = default;

VoicesResult VoicesResultOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseVoicesResult(json);
}

void VoicesResultOperation::Then(std::function<void(const VoicesResult&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseVoicesResult(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void VoicesResultOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

struct TextToSpeech::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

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
    object.set("speechid", speechid);
    object.set("status", TtsStatusToInt(status));
    object.set("success", success);
}

void SpeakResult::read(const FireboltObject& object) {
    if (object.has("speechid")) {
        speechid = object.getUint64("speechid");
    }
    if (object.has("status")) {
        status = TtsStatusFromInt(object.getInt32("status"));
    }
    if (object.has("success")) {
        success = object.getBool("success");
    }
}

void StatusResult::write(FireboltObject& object) const {
    object.set("status", TtsStatusToInt(status));
    object.set("success", success);
}

void StatusResult::read(const FireboltObject& object) {
    if (object.has("status")) {
        status = TtsStatusFromInt(object.getInt32("status"));
    }
    if (object.has("success")) {
        success = object.getBool("success");
    }
}

void SpeechStateResult::write(FireboltObject& object) const {
    object.set("speechstate", SpeechStateToString(speechstate));
    object.set("status", TtsStatusToInt(status));
    object.set("success", success);
}

void SpeechStateResult::read(const FireboltObject& object) {
    if (object.has("speechstate")) {
        speechstate = SpeechStateFromString(object.get("speechstate"));
    }
    if (object.has("status")) {
        status = TtsStatusFromInt(object.getInt32("status"));
    }
    if (object.has("success")) {
        success = object.getBool("success");
    }
}

void VoicesResult::write(FireboltObject& object) const {
    object.set("voices", voices);
    object.set("status", TtsStatusToInt(status));
    object.set("success", success);
}

void VoicesResult::read(const FireboltObject& object) {
    if (object.has("voices")) {
        voices = object.getStringVector("voices");
    }
    if (object.has("status")) {
        status = TtsStatusFromInt(object.getInt32("status"));
    }
    if (object.has("success")) {
        success = object.getBool("success");
    }
}

void firebolt::core::texttospeech::SpeakParams::write(FireboltObject& object) const {
    object.set("text", text);
}

void firebolt::core::texttospeech::SpeakParams::read(const FireboltObject& object) {
    if (object.has("text")) {
        text = object.get("text");
    }
}
void firebolt::core::texttospeech::PauseParams::write(FireboltObject& object) const {
    object.set("speechid", speechid);
}

void firebolt::core::texttospeech::PauseParams::read(const FireboltObject& object) {
    if (object.has("speechid")) {
        speechid = object.getUint64("speechid");
    }
}
void firebolt::core::texttospeech::ResumeParams::write(FireboltObject& object) const {
    object.set("speechid", speechid);
}

void firebolt::core::texttospeech::ResumeParams::read(const FireboltObject& object) {
    if (object.has("speechid")) {
        speechid = object.getUint64("speechid");
    }
}
void firebolt::core::texttospeech::CancelParams::write(FireboltObject& object) const {
    object.set("speechid", speechid);
}

void firebolt::core::texttospeech::CancelParams::read(const FireboltObject& object) {
    if (object.has("speechid")) {
        speechid = object.getUint64("speechid");
    }
}
void firebolt::core::texttospeech::GetSpeechStateParams::write(FireboltObject& object) const {
    object.set("speechid", speechid);
}

void firebolt::core::texttospeech::GetSpeechStateParams::read(const FireboltObject& object) {
    if (object.has("speechid")) {
        speechid = object.getUint64("speechid");
    }
}
void firebolt::core::texttospeech::ListVoicesParams::write(FireboltObject& object) const {
    if (language.has_value()) {
        object.set("language", language.value());
    }
}

void firebolt::core::texttospeech::ListVoicesParams::read(const FireboltObject& object) {
    if (object.has("language")) {
        language = object.get("language");
    }
}



firebolt::core::texttospeech::TextToSpeech::TextToSpeech(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::texttospeech::TextToSpeech::~TextToSpeech() = default;

SpeakResultOperation firebolt::core::texttospeech::TextToSpeech::Speak(std::string text)
{
    FireboltObject request;
    request.set("text", text);
    return SpeakResultOperation(m_impl->client->Send("texttospeech.speak", request.toString()));
}

StatusResultOperation firebolt::core::texttospeech::TextToSpeech::Pause(uint64_t speechid)
{
    FireboltObject request;
    request.set("speechid", speechid);
    return StatusResultOperation(m_impl->client->Send("texttospeech.pause", request.toString()));
}

StatusResultOperation firebolt::core::texttospeech::TextToSpeech::Resume(uint64_t speechid)
{
    FireboltObject request;
    request.set("speechid", speechid);
    return StatusResultOperation(m_impl->client->Send("texttospeech.resume", request.toString()));
}

StatusResultOperation firebolt::core::texttospeech::TextToSpeech::Cancel(uint64_t speechid)
{
    FireboltObject request;
    request.set("speechid", speechid);
    return StatusResultOperation(m_impl->client->Send("texttospeech.cancel", request.toString()));
}

SpeechStateResultOperation firebolt::core::texttospeech::TextToSpeech::Getspeechstate(uint64_t speechid)
{
    FireboltObject request;
    request.set("speechid", speechid);
    return SpeechStateResultOperation(m_impl->client->Send("texttospeech.getSpeechState", request.toString()));
}

VoicesResultOperation firebolt::core::texttospeech::TextToSpeech::Listvoices(std::optional<std::string> language)
{
    FireboltObject request;
    if (language.has_value()) {
        request.set("language", language.value());
    }
    return VoicesResultOperation(m_impl->client->Send("texttospeech.listVoices", request.toString()));
}

UInt64Subscription firebolt::core::texttospeech::TextToSpeech::OnWillSpeak(std::function<void(uint64_t, bool)> listener)
{
    return UInt64Subscription(m_impl->client->Subscribe("texttospeech.onWillSpeak", [listener](const std::string& message) {
        if (message.empty()) {
            listener(0, true);
            return;
        }
        listener(common::detail::ExtractUInt64Payload(message), false);
    }));
}

UInt64Subscription firebolt::core::texttospeech::TextToSpeech::OnSpeechStart(std::function<void(uint64_t, bool)> listener)
{
    return UInt64Subscription(m_impl->client->Subscribe("texttospeech.onSpeechStart", [listener](const std::string& message) {
        if (message.empty()) {
            listener(0, true);
            return;
        }
        listener(common::detail::ExtractUInt64Payload(message), false);
    }));
}

UInt64Subscription firebolt::core::texttospeech::TextToSpeech::OnSpeechPause(std::function<void(uint64_t, bool)> listener)
{
    return UInt64Subscription(m_impl->client->Subscribe("texttospeech.onSpeechPause", [listener](const std::string& message) {
        if (message.empty()) {
            listener(0, true);
            return;
        }
        listener(common::detail::ExtractUInt64Payload(message), false);
    }));
}

UInt64Subscription firebolt::core::texttospeech::TextToSpeech::OnSpeechResume(std::function<void(uint64_t, bool)> listener)
{
    return UInt64Subscription(m_impl->client->Subscribe("texttospeech.onSpeechResume", [listener](const std::string& message) {
        if (message.empty()) {
            listener(0, true);
            return;
        }
        listener(common::detail::ExtractUInt64Payload(message), false);
    }));
}

UInt64Subscription firebolt::core::texttospeech::TextToSpeech::OnSpeechComplete(std::function<void(uint64_t, bool)> listener)
{
    return UInt64Subscription(m_impl->client->Subscribe("texttospeech.onSpeechComplete", [listener](const std::string& message) {
        if (message.empty()) {
            listener(0, true);
            return;
        }
        listener(common::detail::ExtractUInt64Payload(message), false);
    }));
}

UInt64Subscription firebolt::core::texttospeech::TextToSpeech::OnSpeechInterrupted(std::function<void(uint64_t, bool)> listener)
{
    return UInt64Subscription(m_impl->client->Subscribe("texttospeech.onSpeechInterrupted", [listener](const std::string& message) {
        if (message.empty()) {
            listener(0, true);
            return;
        }
        listener(common::detail::ExtractUInt64Payload(message), false);
    }));
}

UInt64Subscription firebolt::core::texttospeech::TextToSpeech::OnNetworkError(std::function<void(uint64_t, bool)> listener)
{
    return UInt64Subscription(m_impl->client->Subscribe("texttospeech.onNetworkError", [listener](const std::string& message) {
        if (message.empty()) {
            listener(0, true);
            return;
        }
        listener(common::detail::ExtractUInt64Payload(message), false);
    }));
}

UInt64Subscription firebolt::core::texttospeech::TextToSpeech::OnPlaybackError(std::function<void(uint64_t, bool)> listener)
{
    return UInt64Subscription(m_impl->client->Subscribe("texttospeech.onPlaybackError", [listener](const std::string& message) {
        if (message.empty()) {
            listener(0, true);
            return;
        }
        listener(common::detail::ExtractUInt64Payload(message), false);
    }));
}

ITextToSpeech& GetTextToSpeechHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(ITextToSpeech), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<TextToSpeech>(std::make_shared<TextToSpeech>(client));
    });
    return *static_cast<ITextToSpeech*>(instance.get());
}


} // namespace texttospeech
} // namespace core
} // namespace firebolt
