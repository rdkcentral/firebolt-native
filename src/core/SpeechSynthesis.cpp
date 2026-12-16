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
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/UInt64Operation.h>
#include <mutex>
#include <unordered_map>

namespace firebolt {
namespace core {
namespace speechsynthesis {

using common::FireboltObject;
using common::FireboltOperation;
using common::BoolOperation;
using common::UInt64Operation;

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
    object.set("name", name);
    object.set("lang", lang);
    object.set("default", defaultValue);
}

void Voice::read(const FireboltObject& object) {
    if (object.has("name")) {
        name = object.get("name");
    }
    if (object.has("lang")) {
        lang = object.get("lang");
    }
    if (object.has("default")) {
        defaultValue = object.getBool("default");
    }
}

void firebolt::core::speechsynthesis::SpeakParams::write(FireboltObject& object) const {
    object.set("text", text);
    if (lang.has_value()) {
        object.set("lang", lang.value());
    }
    if (voice.has_value()) {
        object.set("voice", voice.value());
    }
    if (volume.has_value()) {
        object.set("volume", volume.value());
    }
    if (rate.has_value()) {
        object.set("rate", rate.value());
    }
    if (pitch.has_value()) {
        object.set("pitch", pitch.value());
    }
    if (pii.has_value()) {
        object.set("pii", pii.value());
    }
}

void firebolt::core::speechsynthesis::SpeakParams::read(const FireboltObject& object) {
    if (object.has("text")) {
        text = object.get("text");
    }
    if (object.has("lang")) {
        lang = object.get("lang");
    }
    if (object.has("voice")) {
        voice = object.get("voice");
    }
    if (object.has("volume")) {
        volume = object.getDouble("volume");
    }
    if (object.has("rate")) {
        rate = object.getDouble("rate");
    }
    if (object.has("pitch")) {
        pitch = object.getDouble("pitch");
    }
    if (object.has("pii")) {
        pii = object.getBool("pii");
    }
}
void firebolt::core::speechsynthesis::CancelParams::write(FireboltObject& object) const {
    object.set("utteranceId", utteranceId);
}

void firebolt::core::speechsynthesis::CancelParams::read(const FireboltObject& object) {
    if (object.has("utteranceId")) {
        utteranceId = object.getUint64("utteranceId");
    }
}
void firebolt::core::speechsynthesis::PauseParams::write(FireboltObject& object) const {
    object.set("utteranceId", utteranceId);
}

void firebolt::core::speechsynthesis::PauseParams::read(const FireboltObject& object) {
    if (object.has("utteranceId")) {
        utteranceId = object.getUint64("utteranceId");
    }
}
void firebolt::core::speechsynthesis::ResumeParams::write(FireboltObject& object) const {
    object.set("utteranceId", utteranceId);
}

void firebolt::core::speechsynthesis::ResumeParams::read(const FireboltObject& object) {
    if (object.has("utteranceId")) {
        utteranceId = object.getUint64("utteranceId");
    }
}


void UtteranceEventPayload::write(FireboltObject& object) const {
    object.set("utteranceId", utteranceId);
    object.set("event", UtteranceEventToString(event));
}

void UtteranceEventPayload::read(const FireboltObject& object) {
    if (object.has("utteranceId")) {
        utteranceId = object.getUint64("utteranceId");
    }
    if (object.has("event")) {
        event = UtteranceEventFromString(object.get("event"));
    }
}

struct SpeechSynthesis::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::speechsynthesis::SpeechSynthesis::SpeechSynthesis(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::speechsynthesis::SpeechSynthesis::~SpeechSynthesis() = default;

FireboltOperation firebolt::core::speechsynthesis::SpeechSynthesis::Voices()
{
    return m_impl->client->Send("speechsynthesis.voices", "{}");
}

UInt64Operation firebolt::core::speechsynthesis::SpeechSynthesis::Speak(const SpeakParams& params)
{
    FireboltObject request;
    params.write(request);
    return UInt64Operation(m_impl->client->Send("speechsynthesis.speak", request.toString()));
}

BoolOperation firebolt::core::speechsynthesis::SpeechSynthesis::Cancel(uint64_t utteranceId)
{
    FireboltObject request;
    request.set("utteranceId", utteranceId);
    return BoolOperation(m_impl->client->Send("speechsynthesis.cancel", request.toString()));
}

BoolOperation firebolt::core::speechsynthesis::SpeechSynthesis::Pause(uint64_t utteranceId)
{
    FireboltObject request;
    request.set("utteranceId", utteranceId);
    return BoolOperation(m_impl->client->Send("speechsynthesis.pause", request.toString()));
}

BoolOperation firebolt::core::speechsynthesis::SpeechSynthesis::Resume(uint64_t utteranceId)
{
    FireboltObject request;
    request.set("utteranceId", utteranceId);
    return BoolOperation(m_impl->client->Send("speechsynthesis.resume", request.toString()));
}

FireboltSubscription firebolt::core::speechsynthesis::SpeechSynthesis::OnUtteranceEvent(std::function<void(const std::string&, bool cancelled)> listener)
{
    return m_impl->client->Subscribe("speechsynthesis.onUtteranceEvent", [listener](const std::string& value) {
        listener(value, false);
    });
}

ISpeechSynthesis& GetSpeechSynthesisHandle(core::FireboltClient& client)
{
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<SpeechSynthesis>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<SpeechSynthesis>(client));
        it = newIt;
    }
    return *it->second;
}


} // namespace speechsynthesis
} // namespace core
} // namespace firebolt
