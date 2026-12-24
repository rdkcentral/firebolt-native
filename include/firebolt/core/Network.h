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

#include <chrono>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/StringOperation.h>
#include <firebolt/common/subscriptions/BoolSubscription.h>

namespace firebolt {
namespace core {
namespace network {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::BoolOperation;
using common::StringOperation;
using common::BoolSubscription;

// Primitive type definition
using FireboltString = std::string;

enum class InterfaceType {
    None,  // No active interface
    Ethernet,  // Ethernet connection
    Wifi,  // WiFi connection
};

std::string InterfaceTypeToString(InterfaceType value);
InterfaceType InterfaceTypeFromString(const std::string& str);

struct WiFiSignalQuality {
    uint64_t strength;
    uint64_t snr;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};



// Custom operation for WiFiSignalQuality
class WiFiSignalQualityOperation {
public:
    explicit WiFiSignalQualityOperation(FireboltOperation op);
    ~WiFiSignalQualityOperation();

    WiFiSignalQualityOperation(const WiFiSignalQualityOperation&) = delete;
    WiFiSignalQualityOperation& operator=(const WiFiSignalQualityOperation&) = delete;

    WiFiSignalQualityOperation(WiFiSignalQualityOperation&&) noexcept = default;
    WiFiSignalQualityOperation& operator=(WiFiSignalQualityOperation&&) noexcept = default;

    WiFiSignalQuality Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const WiFiSignalQuality&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

class INetwork {
public:
    virtual ~INetwork() = default;

    virtual BoolOperation GetConnected() = 0;

    virtual StringOperation GetConnectedinterfacetype() = 0;

    virtual WiFiSignalQualityOperation GetWifisignalquality() = 0;

    virtual BoolSubscription OnConnectedChanged(std::function<void(bool, bool cancelled)> listener) = 0;

};


class Network : public INetwork {
public:
    explicit Network(core::FireboltClient& client);

    ~Network();

    BoolOperation GetConnected() override;

    StringOperation GetConnectedinterfacetype() override;

    WiFiSignalQualityOperation GetWifisignalquality() override;

    BoolSubscription OnConnectedChanged(std::function<void(bool, bool cancelled)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


INetwork& GetNetworkHandle(core::FireboltClient& client);

} // namespace network
} // namespace core
} // namespace firebolt
