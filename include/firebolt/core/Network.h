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

std::string InterfaceTypeToString(InterfaceType value);
InterfaceType InterfaceTypeFromString(const std::string& str);

struct WiFiSignalQuality : public FireboltModel<WiFiSignalQuality> {
    uint64_t strength;
    uint64_t snr;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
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
    explicit Network(core::FireboltClient& client);

    FireboltOperation<bool> GetConnected() override;

    FireboltOperation<std::string> GetConnectedinterfacetype() override;

    FireboltOperation<WiFiSignalQuality> GetWifisignalquality() override;

    FireboltSubscription OnConnectedChanged(std::function<void(const bool&, bool cancelled)> listener) override;

protected:
    core::FireboltClient& m_client;

private:
};


INetwork& GetNetworkHandle(core::FireboltClient& client);

} // namespace network
} // namespace core
} // namespace firebolt
