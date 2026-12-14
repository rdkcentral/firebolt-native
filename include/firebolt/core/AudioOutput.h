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

std::string AudioPortToString(AudioPort value);
AudioPort AudioPortFromString(const std::string& str);


class IAudioOutput {
public:
    virtual ~IAudioOutput() = default;

    virtual FireboltOperation<std::vector<AudioPort>> GetConnectedports() = 0;

    virtual FireboltOperation<bool> GetPassthrough() = 0;

    virtual FireboltSubscription OnConnectedPortsChanged(std::function<void(const std::vector<AudioPort>&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnPassthroughChanged(std::function<void(const bool&, bool cancelled)> listener) = 0;

};


class AudioOutput : public IAudioOutput {
public:
    explicit AudioOutput(core::FireboltClient& client);

    FireboltOperation<std::vector<AudioPort>> GetConnectedports() override;

    FireboltOperation<bool> GetPassthrough() override;

    FireboltSubscription OnConnectedPortsChanged(std::function<void(const std::vector<AudioPort>&, bool cancelled)> listener) override;

    FireboltSubscription OnPassthroughChanged(std::function<void(const bool&, bool cancelled)> listener) override;

protected:
    core::FireboltClient& m_client;

private:
};


IAudioOutput& GetAudioOutputHandle(core::FireboltClient& client);

} // namespace audiooutput
} // namespace core
} // namespace firebolt
