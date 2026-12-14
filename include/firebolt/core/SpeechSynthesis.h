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

std::string UtteranceEventToString(UtteranceEvent value);
UtteranceEvent UtteranceEventFromString(const std::string& str);

struct Voice : public FireboltModel<Voice> {
    std::string name;
    std::string lang;
    bool defaultValue;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct SpeakParams : public FireboltModel<SpeakParams> {
    std::string text;
    std::optional<std::string> lang;
    std::optional<std::string> voice;
    std::optional<double> volume;
    std::optional<double> rate;
    std::optional<double> pitch;
    std::optional<bool> pii;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct CancelParams : public FireboltModel<CancelParams> {
    uint64_t utteranceId;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct PauseParams : public FireboltModel<PauseParams> {
    uint64_t utteranceId;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct ResumeParams : public FireboltModel<ResumeParams> {
    uint64_t utteranceId;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct UtteranceEventPayload : public FireboltModel<UtteranceEventPayload> {
    uint64_t utteranceId;
    UtteranceEvent event;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};


class ISpeechSynthesis {
public:
    virtual ~ISpeechSynthesis() = default;

    virtual FireboltOperation<std::vector<Voice>> Voices() = 0;

    virtual FireboltOperation<uint64_t> Speak(const SpeakParams& params) = 0;

    virtual FireboltOperation<void> Cancel(uint64_t utteranceId) = 0;

    virtual FireboltOperation<void> Pause(uint64_t utteranceId) = 0;

    virtual FireboltOperation<void> Resume(uint64_t utteranceId) = 0;

    virtual FireboltSubscription OnUtteranceEvent(std::function<void(const UtteranceEventPayload&, bool cancelled)> listener) = 0;

};


class SpeechSynthesis : public ISpeechSynthesis {
public:
    explicit SpeechSynthesis(core::FireboltClient& client);

    FireboltOperation<std::vector<Voice>> Voices() ;

    FireboltOperation<uint64_t> Speak(const SpeakParams& params) ;

    FireboltOperation<void> Cancel(uint64_t utteranceId) ;

    FireboltOperation<void> Pause(uint64_t utteranceId) ;

    FireboltOperation<void> Resume(uint64_t utteranceId) ;

    FireboltSubscription OnUtteranceEvent(std::function<void(const UtteranceEventPayload&, bool cancelled)> listener) override;

protected:
    core::FireboltClient& m_client;

private:
};


ISpeechSynthesis& GetSpeechSynthesisHandle(core::FireboltClient& client);

} // namespace speechsynthesis
} // namespace core
} // namespace firebolt
