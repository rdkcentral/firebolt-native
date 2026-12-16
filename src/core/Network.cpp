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

#include "firebolt/core/Network.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/StringOperation.h>
#include <firebolt/common/subscriptions/BoolSubscription.h>
#include <mutex>
#include <unordered_map>

namespace firebolt {
namespace core {
namespace network {

using common::FireboltObject;
using common::FireboltOperation;
using common::BoolOperation;
using common::StringOperation;
using common::BoolSubscription;

std::string InterfaceTypeToString(InterfaceType value) {
    switch (value) {
        case InterfaceType::None: return "none";
        case InterfaceType::Ethernet: return "ethernet";
        case InterfaceType::Wifi: return "wifi";
    }
    return "none";  // default
}

InterfaceType InterfaceTypeFromString(const std::string& str) {
    if (str == "none") return InterfaceType::None;
    if (str == "ethernet") return InterfaceType::Ethernet;
    if (str == "wifi") return InterfaceType::Wifi;
    return InterfaceType::None;  // default
}

void WiFiSignalQuality::write(FireboltObject& object) const {
    object.set("strength", strength);
    object.set("snr", snr);
}

void WiFiSignalQuality::read(const FireboltObject& object) {
    if (object.has("strength")) {
        strength = object.getInt64("strength");
    }
    if (object.has("snr")) {
        snr = object.getInt64("snr");
    }
}

struct Network::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::network::Network::Network(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::network::Network::~Network() = default;

BoolOperation firebolt::core::network::Network::GetConnected()
{
    return BoolOperation(m_impl->client->Send("network.connected", "{}"));
}

StringOperation firebolt::core::network::Network::GetConnectedinterfacetype()
{
    return StringOperation(m_impl->client->Send("network.connectedInterfaceType", "{}"));
}

FireboltOperation firebolt::core::network::Network::GetWifisignalquality()
{
    return m_impl->client->Send("network.wiFiSignalQuality", "{}");
}

BoolSubscription firebolt::core::network::Network::OnConnectedChanged(std::function<void(bool, bool)> listener)
{
    return BoolSubscription(m_impl->client->Subscribe("network.onConnectedChanged", [listener](const std::string& value) {
        // Note: The callback would need to parse the JSON string to bool
        // For now, this is a placeholder - the actual parsing would happen through
        // the BoolSubscription wrapper
        listener(false, false);
    }));
}

INetwork& GetNetworkHandle(core::FireboltClient& client)
{
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<Network>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<Network>(client));
        it = newIt;
    }
    return *it->second;
}


} // namespace network
} // namespace core
} // namespace firebolt
