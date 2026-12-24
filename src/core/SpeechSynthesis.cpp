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
#include <firebolt/common/detail/Payload.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/UInt64Operation.h>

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


// VoicesOperation implementation
struct VoicesOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    std::vector<Voice> parseVoices(const std::string& json) const {
        auto node = common::detail::ExtractPayload(json);
        std::vector<Voice> voices;
        if (node.is_array()) {
            for (const auto& item : node) {
                FireboltObject obj;
                obj.fromString(item.dump());
                Voice voice{};
                voice.read(obj);
                voices.push_back(voice);
            }
        }
        return voices;
    }
};

VoicesOperation::VoicesOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

VoicesOperation::~VoicesOperation() = default;

std::vector<Voice> VoicesOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseVoices(json);
}

void VoicesOperation::Then(std::function<void(const std::vector<Voice>&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseVoices(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void VoicesOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// UtteranceEventPayloadSubscription implementation
struct UtteranceEventPayloadSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}
};

UtteranceEventPayloadSubscription::UtteranceEventPayloadSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

UtteranceEventPayloadSubscription::~UtteranceEventPayloadSubscription() = default;

UtteranceEventPayloadSubscription::UtteranceEventPayloadSubscription(UtteranceEventPayloadSubscription&&) noexcept = default;
UtteranceEventPayloadSubscription& UtteranceEventPayloadSubscription::operator=(UtteranceEventPayloadSubscription&&) noexcept = default;

bool UtteranceEventPayloadSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool UtteranceEventPayloadSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool UtteranceEventPayloadSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void UtteranceEventPayloadSubscription::OnEvent(std::function<void(const UtteranceEventPayload&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(UtteranceEventPayload{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        UtteranceEventPayload payload{};
        payload.read(obj);
        callback(payload, false);
    });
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

VoicesOperation firebolt::core::speechsynthesis::SpeechSynthesis::Voices()
{
    return VoicesOperation(m_impl->client->Send("speechsynthesis.voices", "{}"));
}

UInt64Operation firebolt::core::speechsynthesis::SpeechSynthesis::Speak(const SpeakParams& params)
{
    FireboltObject request;
    params.write(request);
    return UInt64Operation(m_impl->client->Send("speechsynthesis.speak", request.toString()));
}

FireboltOperation firebolt::core::speechsynthesis::SpeechSynthesis::Cancel(uint64_t utteranceId)
{
    FireboltObject request;
    request.set("utteranceId", utteranceId);
    return m_impl->client->Send("speechsynthesis.cancel", request.toString());
}

FireboltOperation firebolt::core::speechsynthesis::SpeechSynthesis::Pause(uint64_t utteranceId)
{
    FireboltObject request;
    request.set("utteranceId", utteranceId);
    return m_impl->client->Send("speechsynthesis.pause", request.toString());
}

FireboltOperation firebolt::core::speechsynthesis::SpeechSynthesis::Resume(uint64_t utteranceId)
{
    FireboltObject request;
    request.set("utteranceId", utteranceId);
    return m_impl->client->Send("speechsynthesis.resume", request.toString());
}

UtteranceEventPayloadSubscription firebolt::core::speechsynthesis::SpeechSynthesis::OnUtteranceEvent(std::function<void(const UtteranceEventPayload&, bool)> listener)
{
    return UtteranceEventPayloadSubscription(m_impl->client->Subscribe("speechsynthesis.onUtteranceEvent", [listener](const std::string& message) {
        if (message.empty()) {
            listener(UtteranceEventPayload{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        UtteranceEventPayload payload{};
        payload.read(obj);
        listener(payload, false);
    }));
}

ISpeechSynthesis& GetSpeechSynthesisHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(ISpeechSynthesis), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<SpeechSynthesis>(std::make_shared<SpeechSynthesis>(client));
    });
    return *static_cast<ISpeechSynthesis*>(instance.get());
}


} // namespace speechsynthesis
} // namespace core
} // namespace firebolt
