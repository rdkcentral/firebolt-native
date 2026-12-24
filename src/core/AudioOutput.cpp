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

#include "firebolt/core/AudioOutput.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/detail/Payload.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/StringArrayOperation.h>
#include <firebolt/common/subscriptions/BoolSubscription.h>

namespace firebolt {
namespace core {
namespace audiooutput {

using common::FireboltObject;
using common::FireboltOperation;
using common::BoolOperation;
using common::StringArrayOperation;
using common::FireboltSubscription;
using common::BoolSubscription;

std::string AudioPortToString(AudioPort value) {
    switch (value) {
        case AudioPort::Speakers: return "speakers";
        case AudioPort::Spdif: return "spdif";
        case AudioPort::Analog: return "analog";
        case AudioPort::Hdmi: return "hdmi";
        case AudioPort::Bluetooth: return "bluetooth";
    }
    return "speakers";  // default
}

AudioPort AudioPortFromString(const std::string& str) {
    if (str == "speakers") return AudioPort::Speakers;
    if (str == "spdif") return AudioPort::Spdif;
    if (str == "analog") return AudioPort::Analog;
    if (str == "hdmi") return AudioPort::Hdmi;
    if (str == "bluetooth") return AudioPort::Bluetooth;
    return AudioPort::Speakers;  // default
}

std::vector<AudioPort> AudioPortVectorFromStringArray(const std::vector<std::string>& str_array) {
    std::vector<AudioPort> result;
    result.reserve(str_array.size());
    for (const auto& str : str_array) {
        result.push_back(AudioPortFromString(str));
    }
    return result;
}

std::vector<std::string> AudioPortToStringArray(const std::vector<AudioPort>& enum_array) {
    std::vector<std::string> result;
    result.reserve(enum_array.size());
    for (const auto& val : enum_array) {
        result.push_back(AudioPortToString(val));
    }
    return result;
}

struct AudioOutput::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::audiooutput::AudioOutput::AudioOutput(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::audiooutput::AudioOutput::~AudioOutput() = default;

StringArrayOperation firebolt::core::audiooutput::AudioOutput::GetConnectedports()
{
    return StringArrayOperation(m_impl->client->Send("audiooutput.connectedPorts", "{}"));
}

BoolOperation firebolt::core::audiooutput::AudioOutput::GetPassthrough()
{
    return BoolOperation(m_impl->client->Send("audiooutput.passthrough", "{}"));
}

StringArraySubscription firebolt::core::audiooutput::AudioOutput::OnConnectedPortsChanged(std::function<void(const std::vector<std::string>&, bool)> listener)
{
    return StringArraySubscription(m_impl->client->Subscribe("audiooutput.onConnectedPortsChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener({}, true);
            return;
        }
        listener(common::detail::ExtractStringVectorPayload(message), false);
    }));
}

BoolSubscription firebolt::core::audiooutput::AudioOutput::OnPassthroughChanged(std::function<void(bool, bool)> listener)
{
    return BoolSubscription(m_impl->client->Subscribe("audiooutput.onPassthroughChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(false, true);
            return;
        }
        listener(common::detail::ExtractBoolPayload(message), false);
    }));
}

IAudioOutput& GetAudioOutputHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(IAudioOutput), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<AudioOutput>(std::make_shared<AudioOutput>(client));
    });
    return *static_cast<IAudioOutput*>(instance.get());
}


} // namespace audiooutput
} // namespace core
} // namespace firebolt
