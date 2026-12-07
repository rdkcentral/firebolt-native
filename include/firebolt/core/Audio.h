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
namespace audio {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;



class IAudio {
public:
    virtual ~IAudio() = default;

    virtual FireboltOperation<uint64_t> GetVolume() = 0;

    virtual FireboltOperation<bool> GetMute() = 0;

    virtual FireboltSubscription OnVolumeChanged(std::function<void(const uint64_t&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnMuteChanged(std::function<void(const bool&, bool cancelled)> listener) = 0;

};

class Audio : public IAudio {
public:
    explicit Audio(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<uint64_t> GetVolume() override
    {
        return m_client.Send<uint64_t>("audio.volume", FireboltObject{});
    }

    FireboltOperation<bool> GetMute() override
    {
        return m_client.Send<bool>("audio.mute", FireboltObject{});
    }

    FireboltSubscription OnVolumeChanged(std::function<void(const uint64_t&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<uint64_t>("audio.onVolumeChanged", [listener](const uint64_t& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnMuteChanged(std::function<void(const bool&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<bool>("audio.onMuteChanged", [listener](const bool& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

private:
    core::FireboltClient& m_client;
};

inline IAudio& AudioInterface(core::FireboltClient& client)
{
    return client.GetInterface<Audio>();
}

} // namespace audio
} // namespace core
} // namespace firebolt
