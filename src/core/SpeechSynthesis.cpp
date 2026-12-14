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

#include "firebolt/core/SpeechSynthesis.h"

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace core {
namespace speechsynthesis {

using common::FireboltObject;

std::string UtteranceEventToString(UtteranceEvent value) {
    switch (value) {
        case UtteranceEvent::SynthesisStarting: return "synthesisStarting";
        case UtteranceEvent::PlaybackStarting: return "playbackStarting";
        case UtteranceEvent::Paused: return "paused";
        case UtteranceEvent::Resumed: return "resumed";
        case UtteranceEvent::Completed: return "completed";
        case UtteranceEvent::Interrupted: return "interrupted";
        case UtteranceEvent::NetworkFailed: return "networkFailed";
        case UtteranceEvent::SynthesisFailed: return "synthesisFailed";
        case UtteranceEvent::PlaybackFailed: return "playbackFailed";
    }
    return "synthesisStarting";  // default
}

UtteranceEvent UtteranceEventFromString(const std::string& str) {
    if (str == "synthesisStarting") return UtteranceEvent::SynthesisStarting;
    if (str == "playbackStarting") return UtteranceEvent::PlaybackStarting;
    if (str == "paused") return UtteranceEvent::Paused;
    if (str == "resumed") return UtteranceEvent::Resumed;
    if (str == "completed") return UtteranceEvent::Completed;
    if (str == "interrupted") return UtteranceEvent::Interrupted;
    if (str == "networkFailed") return UtteranceEvent::NetworkFailed;
    if (str == "synthesisFailed") return UtteranceEvent::SynthesisFailed;
    if (str == "playbackFailed") return UtteranceEvent::PlaybackFailed;
    return UtteranceEvent::SynthesisStarting;  // default
}

void Voice::write(FireboltObject& object) const {
    object.set<std::string>("name", name);
    object.set<std::string>("lang", lang);
    object.set<bool>("default", defaultValue);
}

void Voice::read(const FireboltObject& object) {
    if (object.has("name")) {
        name = object.get<std::string>("name");
    }
    if (object.has("lang")) {
        lang = object.get<std::string>("lang");
    }
    if (object.has("default")) {
        defaultValue = object.get<bool>("default");
    }
}

void firebolt::core::speechsynthesis::SpeakParams::write(FireboltObject& object) const {
    object.set<std::string>("text", text);
    if (lang.has_value()) {
        object.set<std::string>("lang", lang.value());
    }
    if (voice.has_value()) {
        object.set<std::string>("voice", voice.value());
    }
    if (volume.has_value()) {
        object.set<double>("volume", volume.value());
    }
    if (rate.has_value()) {
        object.set<double>("rate", rate.value());
    }
    if (pitch.has_value()) {
        object.set<double>("pitch", pitch.value());
    }
    if (pii.has_value()) {
        object.set<bool>("pii", pii.value());
    }
}

void firebolt::core::speechsynthesis::SpeakParams::read(const FireboltObject& object) {
    if (object.has("text")) {
        text = object.get<std::string>("text");
    }
    if (object.has("lang")) {
        lang = object.get<std::string>("lang");
    }
    if (object.has("voice")) {
        voice = object.get<std::string>("voice");
    }
    if (object.has("volume")) {
        volume = object.get<double>("volume");
    }
    if (object.has("rate")) {
        rate = object.get<double>("rate");
    }
    if (object.has("pitch")) {
        pitch = object.get<double>("pitch");
    }
    if (object.has("pii")) {
        pii = object.get<bool>("pii");
    }
}
void firebolt::core::speechsynthesis::CancelParams::write(FireboltObject& object) const {
    object.set<uint64_t>("utteranceId", utteranceId);
}

void firebolt::core::speechsynthesis::CancelParams::read(const FireboltObject& object) {
    if (object.has("utteranceId")) {
        utteranceId = object.get<uint64_t>("utteranceId");
    }
}
void firebolt::core::speechsynthesis::PauseParams::write(FireboltObject& object) const {
    object.set<uint64_t>("utteranceId", utteranceId);
}

void firebolt::core::speechsynthesis::PauseParams::read(const FireboltObject& object) {
    if (object.has("utteranceId")) {
        utteranceId = object.get<uint64_t>("utteranceId");
    }
}
void firebolt::core::speechsynthesis::ResumeParams::write(FireboltObject& object) const {
    object.set<uint64_t>("utteranceId", utteranceId);
}

void firebolt::core::speechsynthesis::ResumeParams::read(const FireboltObject& object) {
    if (object.has("utteranceId")) {
        utteranceId = object.get<uint64_t>("utteranceId");
    }
}


void UtteranceEventPayload::write(FireboltObject& object) const {
    object.set<uint64_t>("utteranceId", utteranceId);
    object.set<std::string>("event", UtteranceEventToString(event));
}

void UtteranceEventPayload::read(const FireboltObject& object) {
    if (object.has("utteranceId")) {
        utteranceId = object.get<uint64_t>("utteranceId");
    }
    if (object.has("event")) {
        event = UtteranceEventFromString(object.get<std::string>("event"));
    }
}

firebolt::core::speechsynthesis::SpeechSynthesis::SpeechSynthesis(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<std::vector<Voice>> firebolt::core::speechsynthesis::SpeechSynthesis::Voices()
{
    return m_client.Send<std::vector<Voice>>("speechsynthesis.voices", FireboltObject{});
}

FireboltOperation<uint64_t> firebolt::core::speechsynthesis::SpeechSynthesis::Speak(const SpeakParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<uint64_t>("speechsynthesis.speak", request);
}

FireboltOperation<void> firebolt::core::speechsynthesis::SpeechSynthesis::Cancel(uint64_t utteranceId)
{
    FireboltObject request;
    request.set<uint64_t>("utteranceId", utteranceId);
    return m_client.Send<void>("speechsynthesis.cancel", request);
}

FireboltOperation<void> firebolt::core::speechsynthesis::SpeechSynthesis::Pause(uint64_t utteranceId)
{
    FireboltObject request;
    request.set<uint64_t>("utteranceId", utteranceId);
    return m_client.Send<void>("speechsynthesis.pause", request);
}

FireboltOperation<void> firebolt::core::speechsynthesis::SpeechSynthesis::Resume(uint64_t utteranceId)
{
    FireboltObject request;
    request.set<uint64_t>("utteranceId", utteranceId);
    return m_client.Send<void>("speechsynthesis.resume", request);
}

FireboltSubscription firebolt::core::speechsynthesis::SpeechSynthesis::OnUtteranceEvent(std::function<void(const UtteranceEventPayload&, bool cancelled)> listener)
{
    return m_client.Subscribe<UtteranceEventPayload>("speechsynthesis.onUtteranceEvent", [listener](const UtteranceEventPayload& value, bool cancelled) {
        listener(value, cancelled);
    });
}

ISpeechSynthesis& GetSpeechSynthesisHandle(core::FireboltClient& client)
{
    return static_cast<ISpeechSynthesis&>(client.GetInterface<SpeechSynthesis>());
}


} // namespace speechsynthesis
} // namespace core
} // namespace firebolt
