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

namespace firebolt {
namespace core {
namespace network {

using common::FireboltObject;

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
    object.set<int64_t>("strength", strength);
    object.set<int64_t>("snr", snr);
}

void WiFiSignalQuality::read(const FireboltObject& object) {
    if (object.has("strength")) {
        strength = object.get<int64_t>("strength");
    }
    if (object.has("snr")) {
        snr = object.get<int64_t>("snr");
    }
}




firebolt::core::network::Network::Network(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<bool> firebolt::core::network::Network::GetConnected()
{
    return m_client.Send<bool>("network.connected", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::network::Network::GetConnectedinterfacetype()
{
    return m_client.Send<std::string>("network.connectedInterfaceType", FireboltObject{});
}

FireboltOperation<WiFiSignalQuality> firebolt::core::network::Network::GetWifisignalquality()
{
    return m_client.Send<WiFiSignalQuality>("network.wiFiSignalQuality", FireboltObject{});
}

FireboltSubscription firebolt::core::network::Network::OnConnectedChanged(std::function<void(const bool&, bool cancelled)> listener)
{
    return m_client.Subscribe<bool>("network.onConnectedChanged", [listener](const bool& value, bool cancelled) {
        listener(value, cancelled);
    });
}

INetwork& GetNetworkHandle(core::FireboltClient& client)
{
    return static_cast<INetwork&>(client.GetInterface<Network>());
}


} // namespace network
} // namespace core
} // namespace firebolt
