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

namespace firebolt {
namespace core {
namespace audiooutput {

using common::FireboltObject;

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




firebolt::core::audiooutput::AudioOutput::AudioOutput(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<std::vector<AudioPort>> firebolt::core::audiooutput::AudioOutput::GetConnectedports()
{
    return m_client.Send<std::vector<AudioPort>>("audiooutput.connectedPorts", FireboltObject{});
}

FireboltOperation<bool> firebolt::core::audiooutput::AudioOutput::GetPassthrough()
{
    return m_client.Send<bool>("audiooutput.passthrough", FireboltObject{});
}

FireboltSubscription firebolt::core::audiooutput::AudioOutput::OnConnectedPortsChanged(std::function<void(const std::vector<AudioPort>&, bool cancelled)> listener)
{
    return m_client.Subscribe<std::vector<std::string>>("audiooutput.onConnectedPortsChanged", [listener](const std::vector<std::string>& value, bool cancelled) {
        listener(AudioPortVectorFromStringArray(value), cancelled);
    });
}

FireboltSubscription firebolt::core::audiooutput::AudioOutput::OnPassthroughChanged(std::function<void(const bool&, bool cancelled)> listener)
{
    return m_client.Subscribe<bool>("audiooutput.onPassthroughChanged", [listener](const bool& value, bool cancelled) {
        listener(value, cancelled);
    });
}

IAudioOutput& GetAudioOutputHandle(core::FireboltClient& client)
{
    return static_cast<IAudioOutput&>(client.GetInterface<AudioOutput>());
}


} // namespace audiooutput
} // namespace core
} // namespace firebolt
