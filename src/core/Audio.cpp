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

#include "firebolt/core/Audio.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/UInt64Operation.h>
#include <firebolt/common/subscriptions/BoolSubscription.h>
#include <firebolt/common/subscriptions/UInt64Subscription.h>
#include <mutex>
#include <unordered_map>

namespace firebolt {
namespace core {
namespace audio {

using common::FireboltObject;
using common::FireboltOperation;
using common::BoolOperation;
using common::UInt64Operation;
using common::BoolSubscription;
using common::UInt64Subscription;


struct Audio::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::audio::Audio::Audio(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::audio::Audio::~Audio() = default;

UInt64Operation firebolt::core::audio::Audio::GetVolume()
{
    return UInt64Operation(m_impl->client->Send("audio.volume", "{}"));
}

BoolOperation firebolt::core::audio::Audio::GetMute()
{
    return BoolOperation(m_impl->client->Send("audio.mute", "{}"));
}

UInt64Subscription firebolt::core::audio::Audio::OnVolumeChanged(std::function<void(uint64_t, bool)> listener)
{
    return UInt64Subscription(m_impl->client->Subscribe("audio.onVolumeChanged", [listener](const std::string& value) {
        // Note: The callback would need to parse the JSON string to uint64_t
        // For now, this is a placeholder - the actual parsing would happen through
        // the UInt64Subscription wrapper
        listener(0, false);
    }));
}

BoolSubscription firebolt::core::audio::Audio::OnMuteChanged(std::function<void(bool, bool)> listener)
{
    return BoolSubscription(m_impl->client->Subscribe("audio.onMuteChanged", [listener](const std::string& value) {
        // Note: The callback would need to parse the JSON string to bool
        // For now, this is a placeholder - the actual parsing would happen through
        // the BoolSubscription wrapper
        listener(false, false);
    }));
}

IAudio& GetAudioHandle(core::FireboltClient& client)
{
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<Audio>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<Audio>(client));
        it = newIt;
    }
    return *it->second;
}


} // namespace audio
} // namespace core
} // namespace firebolt
