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

#include <chrono>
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
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/UInt64Operation.h>

namespace firebolt {
namespace core {
namespace speechsynthesis {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::BoolOperation;
using common::UInt64Operation;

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

struct Voice {
    std::string name;
    std::string lang;
    bool defaultValue;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct SpeakParams {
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
struct CancelParams {
    uint64_t utteranceId;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct PauseParams {
    uint64_t utteranceId;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct ResumeParams {
    uint64_t utteranceId;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct UtteranceEventPayload {
    uint64_t utteranceId;
    UtteranceEvent event;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};



// Custom operation for the voices list
class VoicesOperation {
public:
    explicit VoicesOperation(FireboltOperation op);
    ~VoicesOperation();

    VoicesOperation(const VoicesOperation&) = delete;
    VoicesOperation& operator=(const VoicesOperation&) = delete;

    VoicesOperation(VoicesOperation&&) noexcept = default;
    VoicesOperation& operator=(VoicesOperation&&) noexcept = default;

    std::vector<Voice> Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const std::vector<Voice>&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

// Typed subscription wrapper for utterance events
class UtteranceEventPayloadSubscription {
public:
    explicit UtteranceEventPayloadSubscription(FireboltSubscription subscription);
    ~UtteranceEventPayloadSubscription();

    UtteranceEventPayloadSubscription(const UtteranceEventPayloadSubscription&) = delete;
    UtteranceEventPayloadSubscription& operator=(const UtteranceEventPayloadSubscription&) = delete;

    UtteranceEventPayloadSubscription(UtteranceEventPayloadSubscription&&) noexcept = default;
    UtteranceEventPayloadSubscription& operator=(UtteranceEventPayloadSubscription&&) noexcept = default;

    bool IsValid() const;
    bool IsActive() const;
    bool Unsubscribe();
    void OnEvent(std::function<void(const UtteranceEventPayload&, bool)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

class ISpeechSynthesis {
public:
    virtual ~ISpeechSynthesis() = default;

    virtual VoicesOperation Voices() = 0;

    virtual UInt64Operation Speak(const SpeakParams& params) = 0;

    virtual FireboltOperation Cancel(uint64_t utteranceId) = 0;

    virtual FireboltOperation Pause(uint64_t utteranceId) = 0;

    virtual FireboltOperation Resume(uint64_t utteranceId) = 0;

    virtual UtteranceEventPayloadSubscription OnUtteranceEvent(std::function<void(const UtteranceEventPayload&, bool)> listener) = 0;

};


class SpeechSynthesis : public ISpeechSynthesis {
public:
    explicit SpeechSynthesis(core::FireboltClient& client);

    ~SpeechSynthesis();

    VoicesOperation Voices();

    UInt64Operation Speak(const SpeakParams& params);

    FireboltOperation Cancel(uint64_t utteranceId);

    FireboltOperation Pause(uint64_t utteranceId);

    FireboltOperation Resume(uint64_t utteranceId);

    UtteranceEventPayloadSubscription OnUtteranceEvent(std::function<void(const UtteranceEventPayload&, bool)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


ISpeechSynthesis& GetSpeechSynthesisHandle(core::FireboltClient& client);

} // namespace speechsynthesis
} // namespace core
} // namespace firebolt
