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
namespace audiooutput {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class AudioPort {
    Speakers,  // Built-in speakers
    Spdif,  // SPDIF (coax or optical)
    Analog,  // Analog audio output
    Hdmi,  // HDMI/ARC/eARC output
    Bluetooth,  // Bluetooth audio output
};

inline static std::string AudioPortToString(AudioPort value) {
    switch (value) {
        case AudioPort::Speakers: return "speakers";
        case AudioPort::Spdif: return "spdif";
        case AudioPort::Analog: return "analog";
        case AudioPort::Hdmi: return "hdmi";
        case AudioPort::Bluetooth: return "bluetooth";
    }
    return "speakers";  // default
}

inline static AudioPort AudioPortFromString(const std::string& str) {
    if (str == "speakers") return AudioPort::Speakers;
    if (str == "spdif") return AudioPort::Spdif;
    if (str == "analog") return AudioPort::Analog;
    if (str == "hdmi") return AudioPort::Hdmi;
    if (str == "bluetooth") return AudioPort::Bluetooth;
    return AudioPort::Speakers;  // default
}


class IAudioOutput {
public:
    virtual ~IAudioOutput() = default;

    virtual FireboltOperation<std::vector<std::string>> GetConnectedports() = 0;

    virtual FireboltOperation<bool> GetPassthrough() = 0;

    virtual FireboltSubscription OnConnectedPortsChanged(std::function<void(const std::vector<std::string>&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnPassthroughChanged(std::function<void(const bool&, bool cancelled)> listener) = 0;

};

class AudioOutput : public IAudioOutput {
public:
    explicit AudioOutput(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<std::vector<std::string>> GetConnectedports() override
    {
        return m_client.Send<std::vector<std::string>>("audiooutput.connectedPorts", FireboltObject{});
    }

    FireboltOperation<bool> GetPassthrough() override
    {
        return m_client.Send<bool>("audiooutput.passthrough", FireboltObject{});
    }

    FireboltSubscription OnConnectedPortsChanged(std::function<void(const std::vector<std::string>&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<std::vector<std::string>>("audiooutput.onConnectedPortsChanged", [listener](const std::vector<std::string>& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnPassthroughChanged(std::function<void(const bool&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<bool>("audiooutput.onPassthroughChanged", [listener](const bool& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

private:
    core::FireboltClient& m_client;
};

inline IAudioOutput& AudioOutputInterface(core::FireboltClient& client)
{
    return client.GetInterface<AudioOutput>();
}

} // namespace audiooutput
} // namespace core
} // namespace firebolt
