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
namespace speechsynthesis {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class UtteranceEvent {
    SynthesisStarting,  // Text to audio conversion is being started
    PlaybackStarting,  // Audio playback is being started
    Paused,  // Utterance has been paused while playing
    Resumed,  // Paused utterance has resumed playing
    Completed,  // Utterance has completed successfully
    Interrupted,  // Utterance stopped by speak or cancel call
    NetworkFailed,  // System unable to contact voice synthesis backend
    SynthesisFailed,  // System unable to synthesize utterance
    PlaybackFailed,  // System unable to play utterance
};

inline static std::string UtteranceEventToString(UtteranceEvent value) {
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

inline static UtteranceEvent UtteranceEventFromString(const std::string& str) {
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

struct Voice : public FireboltModel<Voice> {
    std::string name;
    std::string lang;
    bool isDefault;

    void write(FireboltObject& object) const {
        object.set<std::string>("name", name);
        object.set<std::string>("lang", lang);
        object.set<bool>("isDefault", isDefault);
    }

    void read(const FireboltObject& object) {
        if (object.has("name")) {
            name = object.get<std::string>("name");
        }
        if (object.has("lang")) {
            lang = object.get<std::string>("lang");
        }
        if (object.has("isDefault")) {
            isDefault = object.get<bool>("isDefault");
        }
    }
};

struct SpeakParams {
    std::string text;
    std::optional<std::string> lang;
    std::optional<std::string> voice;
    std::optional<double> volume;
    std::optional<double> rate;
    std::optional<double> pitch;
    std::optional<bool> pii;

    void write(FireboltObject& object) const {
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

    void read(const FireboltObject& object) {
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
};
struct CancelParams {
    uint64_t utteranceId;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("utteranceId", utteranceId);
    }

    void read(const FireboltObject& object) {
        if (object.has("utteranceId")) {
            utteranceId = object.get<uint64_t>("utteranceId");
        }
    }
};
struct PauseParams {
    uint64_t utteranceId;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("utteranceId", utteranceId);
    }

    void read(const FireboltObject& object) {
        if (object.has("utteranceId")) {
            utteranceId = object.get<uint64_t>("utteranceId");
        }
    }
};
struct ResumeParams {
    uint64_t utteranceId;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("utteranceId", utteranceId);
    }

    void read(const FireboltObject& object) {
        if (object.has("utteranceId")) {
            utteranceId = object.get<uint64_t>("utteranceId");
        }
    }
};

struct UtteranceEventPayload : public FireboltModel<UtteranceEventPayload> {
    uint64_t utteranceId;
    UtteranceEvent event;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("utteranceId", utteranceId);
        object.set<std::string>("event", UtteranceEventToString(event));
    }

    void read(const FireboltObject& object) {
        if (object.has("utteranceId")) {
            utteranceId = object.get<uint64_t>("utteranceId");
        }
        if (object.has("event")) {
            event = UtteranceEventFromString(object.get<std::string>("event"));
        }
    }
};


class ISpeechSynthesis {
public:
    virtual ~ISpeechSynthesis() = default;

    virtual FireboltOperation<std::vector<Voice>> Voices() = 0;

    virtual FireboltOperation<uint64_t> Speak(std::string text, std::optional<std::string> lang = std::nullopt, std::optional<std::string> voice = std::nullopt, std::optional<double> volume = std::nullopt, std::optional<double> rate = std::nullopt, std::optional<double> pitch = std::nullopt, std::optional<bool> pii = std::nullopt) = 0;

    virtual FireboltOperation<void> Cancel(uint64_t utteranceId) = 0;

    virtual FireboltOperation<void> Pause(uint64_t utteranceId) = 0;

    virtual FireboltOperation<void> Resume(uint64_t utteranceId) = 0;

    virtual FireboltSubscription OnUtteranceEvent(std::function<void(const UtteranceEventPayload&, bool cancelled)> listener) = 0;

};

class SpeechSynthesis : public ISpeechSynthesis {
public:
    explicit SpeechSynthesis(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<std::vector<Voice>> Voices() override
    {
        return m_client.Send<std::vector<Voice>>("speechsynthesis.voices", FireboltObject{});
    }

    FireboltOperation<uint64_t> Speak(std::string text, std::optional<std::string> lang = std::nullopt, std::optional<std::string> voice = std::nullopt, std::optional<double> volume = std::nullopt, std::optional<double> rate = std::nullopt, std::optional<double> pitch = std::nullopt, std::optional<bool> pii = std::nullopt) override
    {
        SpeakParams params;
        params.text = text;
        params.lang = lang;
        params.voice = voice;
        params.volume = volume;
        params.rate = rate;
        params.pitch = pitch;
        params.pii = pii;
        FireboltObject request;
        params.write(request);
        return m_client.Send<uint64_t>("speechsynthesis.speak", request);
    }

    FireboltOperation<void> Cancel(uint64_t utteranceId) override
    {
        CancelParams params;
        params.utteranceId = utteranceId;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("speechsynthesis.cancel", request);
    }

    FireboltOperation<void> Pause(uint64_t utteranceId) override
    {
        PauseParams params;
        params.utteranceId = utteranceId;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("speechsynthesis.pause", request);
    }

    FireboltOperation<void> Resume(uint64_t utteranceId) override
    {
        ResumeParams params;
        params.utteranceId = utteranceId;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("speechsynthesis.resume", request);
    }

    FireboltSubscription OnUtteranceEvent(std::function<void(const UtteranceEventPayload&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<UtteranceEventPayload>("speechsynthesis.onUtteranceEvent", [listener](const UtteranceEventPayload& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

private:
    core::FireboltClient& m_client;
};

inline ISpeechSynthesis& SpeechSynthesisInterface(core::FireboltClient& client)
{
    return client.GetInterface<SpeechSynthesis>();
}

} // namespace speechsynthesis
} // namespace core
} // namespace firebolt
