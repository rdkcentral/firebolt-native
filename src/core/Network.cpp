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
#include <firebolt/common/detail/Payload.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/StringOperation.h>
#include <firebolt/common/subscriptions/BoolSubscription.h>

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


// WiFiSignalQualityOperation implementation
struct WiFiSignalQualityOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    WiFiSignalQuality parseQuality(const std::string& json) const {
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        WiFiSignalQuality result{};
        result.read(obj);
        return result;
    }
};

WiFiSignalQualityOperation::WiFiSignalQualityOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

WiFiSignalQualityOperation::~WiFiSignalQualityOperation() = default;

WiFiSignalQuality WiFiSignalQualityOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseQuality(json);
}

void WiFiSignalQualityOperation::Then(std::function<void(const WiFiSignalQuality&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseQuality(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void WiFiSignalQualityOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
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

WiFiSignalQualityOperation firebolt::core::network::Network::GetWifisignalquality()
{
    return WiFiSignalQualityOperation(m_impl->client->Send("network.wiFiSignalQuality", "{}"));
}

BoolSubscription firebolt::core::network::Network::OnConnectedChanged(std::function<void(bool, bool)> listener)
{
    return BoolSubscription(m_impl->client->Subscribe("network.onConnectedChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(false, true);
            return;
        }
        listener(common::detail::ExtractBoolPayload(message), false);
    }));
}

INetwork& GetNetworkHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(INetwork), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<Network>(std::make_shared<Network>(client));
    });
    return *static_cast<INetwork*>(instance.get());
}


} // namespace network
} // namespace core
} // namespace firebolt
