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
namespace network {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class InterfaceType {
    None,  // No active interface
    Ethernet,  // Ethernet connection
    Wifi,  // WiFi connection
};

inline static std::string InterfaceTypeToString(InterfaceType value) {
    switch (value) {
        case InterfaceType::None: return "none";
        case InterfaceType::Ethernet: return "ethernet";
        case InterfaceType::Wifi: return "wifi";
    }
    return "none";  // default
}

inline static InterfaceType InterfaceTypeFromString(const std::string& str) {
    if (str == "none") return InterfaceType::None;
    if (str == "ethernet") return InterfaceType::Ethernet;
    if (str == "wifi") return InterfaceType::Wifi;
    return InterfaceType::None;  // default
}

struct WiFiSignalQuality : public FireboltModel<WiFiSignalQuality> {
    uint64_t strength;
    uint64_t snr;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("strength", strength);
        object.set<uint64_t>("snr", snr);
    }

    void read(const FireboltObject& object) {
        if (object.has("strength")) {
            strength = object.get<uint64_t>("strength");
        }
        if (object.has("snr")) {
            snr = object.get<uint64_t>("snr");
        }
    }
};


class INetwork {
public:
    virtual ~INetwork() = default;

    virtual FireboltOperation<bool> GetConnected() = 0;

    virtual FireboltOperation<std::string> GetConnectedinterfacetype() = 0;

    virtual FireboltOperation<WiFiSignalQuality> GetWifisignalquality() = 0;

    virtual FireboltSubscription OnConnectedChanged(std::function<void(const bool&, bool cancelled)> listener) = 0;

};

class Network : public INetwork {
public:
    explicit Network(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<bool> GetConnected() override
    {
        return m_client.Send<bool>("network.connected", FireboltObject{});
    }

    FireboltOperation<std::string> GetConnectedinterfacetype() override
    {
        return m_client.Send<std::string>("network.connectedInterfaceType", FireboltObject{});
    }

    FireboltOperation<WiFiSignalQuality> GetWifisignalquality() override
    {
        return m_client.Send<WiFiSignalQuality>("network.wiFiSignalQuality", FireboltObject{});
    }

    FireboltSubscription OnConnectedChanged(std::function<void(const bool&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<bool>("network.onConnectedChanged", [listener](const bool& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

private:
    core::FireboltClient& m_client;
};

inline INetwork& NetworkInterface(core::FireboltClient& client)
{
    return client.GetInterface<Network>();
}

} // namespace network
} // namespace core
} // namespace firebolt
