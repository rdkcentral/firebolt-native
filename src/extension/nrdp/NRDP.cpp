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

#include "firebolt/extension/nrdp/NRDP.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/detail/Payload.h>

namespace firebolt {
namespace extension {
namespace nrdp {

using common::FireboltObject;
using common::StringOperation;

std::string InterfaceTypeToString(InterfaceType value) {
    switch (value) {
        case InterfaceType::Ethernet: return "ethernet";
        case InterfaceType::Wifi: return "wifi";
    }
    return "ethernet";  // default
}

InterfaceType InterfaceTypeFromString(const std::string& str) {
    if (str == "ethernet") return InterfaceType::Ethernet;
    if (str == "wifi") return InterfaceType::Wifi;
    return InterfaceType::Ethernet;  // default
}

std::string InterfaceProtocolToString(InterfaceProtocol value) {
    switch (value) {
        case InterfaceProtocol::Unknown: return "unknown";
        case InterfaceProtocol::_100base_tx: return "100base_tx";
        case InterfaceProtocol::_1000base_t: return "1000base_t";
        case InterfaceProtocol::_802_11ac: return "802_11ac";
        case InterfaceProtocol::_802_11ax: return "802_11ax";
        case InterfaceProtocol::_802_11be: return "802_11be";
    }
    return "unknown";  // default
}

InterfaceProtocol InterfaceProtocolFromString(const std::string& str) {
    if (str == "unknown") return InterfaceProtocol::Unknown;
    if (str == "100base_tx") return InterfaceProtocol::_100base_tx;
    if (str == "1000base_t") return InterfaceProtocol::_1000base_t;
    if (str == "802_11ac") return InterfaceProtocol::_802_11ac;
    if (str == "802_11ax") return InterfaceProtocol::_802_11ax;
    if (str == "802_11be") return InterfaceProtocol::_802_11be;
    return InterfaceProtocol::Unknown;  // default
}

void Interface::write(FireboltObject& object) const {
    object.set("name", name);
    object.set("type", InterfaceTypeToString(type));
    object.set("protocol", InterfaceProtocolToString(protocol));
    object.set("enabled", enabled);
    object.set("connected", connected);
    object.set("preferred", preferred);
}

void Interface::read(const FireboltObject& object) {
    if (object.has("name")) {
        name = object.get("name");
    }
    if (object.has("type")) {
        type = InterfaceTypeFromString(object.get("type"));
    }
    if (object.has("protocol")) {
        protocol = InterfaceProtocolFromString(object.get("protocol"));
    }
    if (object.has("enabled")) {
        enabled = object.getBool("enabled");
    }
    if (object.has("connected")) {
        connected = object.getBool("connected");
    }
    if (object.has("preferred")) {
        preferred = object.getBool("preferred");
    }
}

void InterfaceConfigResult::write(FireboltObject& object) const {
    object.set("ipv4Address", ipv4Address);
    object.set("ipv4DNSAddresses", ipv4DNSAddresses);
    object.set("ipv6Addresses", ipv6Addresses);
    object.set("ipv6DNSAddresses", ipv6DNSAddresses);
}

void InterfaceConfigResult::read(const FireboltObject& object) {
    if (object.has("ipv4Address")) {
        ipv4Address = object.get("ipv4Address");
    }
    if (object.has("ipv4DNSAddresses")) {
        ipv4DNSAddresses = object.getStringVector("ipv4DNSAddresses");
    }
    if (object.has("ipv6Addresses")) {
        ipv6Addresses = object.getStringVector("ipv6Addresses");
    }
    if (object.has("ipv6DNSAddresses")) {
        ipv6DNSAddresses = object.getStringVector("ipv6DNSAddresses");
    }
}
void InterfaceStatisticsResultInterfaceStats::write(FireboltObject& object) const {
    object.set("txPackets", txPackets);
    object.set("txError", txError);
    object.set("txDropped", txDropped);
    object.set("txFifoErrors", txFifoErrors);
    object.set("txCarrierErrors", txCarrierErrors);
    object.set("rxPackets", rxPackets);
    object.set("rxError", rxError);
    object.set("rxDropped", rxDropped);
    object.set("rxFifoErrors", rxFifoErrors);
    object.set("rxFrameErrors", rxFrameErrors);
    object.set("linkTxBitRate", linkTxBitRate);
    object.set("linkRxBitRate", linkRxBitRate);
}

void InterfaceStatisticsResultInterfaceStats::read(const FireboltObject& object) {
    if (object.has("txPackets")) {
        txPackets = object.getUint64("txPackets");
    }
    if (object.has("txError")) {
        txError = object.getUint64("txError");
    }
    if (object.has("txDropped")) {
        txDropped = object.getUint64("txDropped");
    }
    if (object.has("txFifoErrors")) {
        txFifoErrors = object.getUint64("txFifoErrors");
    }
    if (object.has("txCarrierErrors")) {
        txCarrierErrors = object.getUint64("txCarrierErrors");
    }
    if (object.has("rxPackets")) {
        rxPackets = object.getUint64("rxPackets");
    }
    if (object.has("rxError")) {
        rxError = object.getUint64("rxError");
    }
    if (object.has("rxDropped")) {
        rxDropped = object.getUint64("rxDropped");
    }
    if (object.has("rxFifoErrors")) {
        rxFifoErrors = object.getUint64("rxFifoErrors");
    }
    if (object.has("rxFrameErrors")) {
        rxFrameErrors = object.getUint64("rxFrameErrors");
    }
    if (object.has("linkTxBitRate")) {
        linkTxBitRate = object.getUint64("linkTxBitRate");
    }
    if (object.has("linkRxBitRate")) {
        linkRxBitRate = object.getUint64("linkRxBitRate");
    }
}

void InterfaceStatisticsResultWirelessStats::write(FireboltObject& object) const {
    object.set("wirelessFrequency", wirelessFrequency);
    object.set("wirelessQuality", wirelessQuality);
    object.set("wirelessSignal", wirelessSignal);
    object.set("wirelessTxBitrate", wirelessTxBitrate);
    object.set("wirelessRxBitrate", wirelessRxBitrate);
    object.set("wirelessInactiveTime", wirelessInactiveTime);
    object.set("wirelessRxBytes", wirelessRxBytes);
    object.set("wirelessRxPackets", wirelessRxPackets);
    object.set("wirelessRxDropped", wirelessRxDropped);
    object.set("wirelessTxBytes", wirelessTxBytes);
    object.set("wirelessTxPackets", wirelessTxPackets);
    object.set("wirelessTxRetries", wirelessTxRetries);
    object.set("wirelessTxFailed", wirelessTxFailed);
    object.set("wirelessExpectedThroughput", wirelessExpectedThroughput);
}

void InterfaceStatisticsResultWirelessStats::read(const FireboltObject& object) {
    if (object.has("wirelessFrequency")) {
        wirelessFrequency = object.getUint64("wirelessFrequency");
    }
    if (object.has("wirelessQuality")) {
        wirelessQuality = object.getUint64("wirelessQuality");
    }
    if (object.has("wirelessSignal")) {
        wirelessSignal = object.get("wirelessSignal");
    }
    if (object.has("wirelessTxBitrate")) {
        wirelessTxBitrate = object.getUint64("wirelessTxBitrate");
    }
    if (object.has("wirelessRxBitrate")) {
        wirelessRxBitrate = object.getUint64("wirelessRxBitrate");
    }
    if (object.has("wirelessInactiveTime")) {
        wirelessInactiveTime = object.getUint64("wirelessInactiveTime");
    }
    if (object.has("wirelessRxBytes")) {
        wirelessRxBytes = object.getUint64("wirelessRxBytes");
    }
    if (object.has("wirelessRxPackets")) {
        wirelessRxPackets = object.getUint64("wirelessRxPackets");
    }
    if (object.has("wirelessRxDropped")) {
        wirelessRxDropped = object.getUint64("wirelessRxDropped");
    }
    if (object.has("wirelessTxBytes")) {
        wirelessTxBytes = object.getUint64("wirelessTxBytes");
    }
    if (object.has("wirelessTxPackets")) {
        wirelessTxPackets = object.getUint64("wirelessTxPackets");
    }
    if (object.has("wirelessTxRetries")) {
        wirelessTxRetries = object.getUint64("wirelessTxRetries");
    }
    if (object.has("wirelessTxFailed")) {
        wirelessTxFailed = object.getUint64("wirelessTxFailed");
    }
    if (object.has("wirelessExpectedThroughput")) {
        wirelessExpectedThroughput = object.getUint64("wirelessExpectedThroughput");
    }
}

void InterfaceStatisticsResult::write(FireboltObject& object) const {
    if (interfaceStats.has_value()) {
        FireboltObject nested_interfaceStats;
        interfaceStats.value().write(nested_interfaceStats);
        object.setObject("interfaceStats", nested_interfaceStats);
    }
    if (wirelessStats.has_value()) {
        FireboltObject nested_wirelessStats;
        wirelessStats.value().write(nested_wirelessStats);
        object.setObject("wirelessStats", nested_wirelessStats);
    }
}

void InterfaceStatisticsResult::read(const FireboltObject& object) {
    if (object.has("interfaceStats")) {
        interfaceStats.emplace().read(object.getObject("interfaceStats"));
    }
    if (object.has("wirelessStats")) {
        wirelessStats.emplace().read(object.getObject("wirelessStats"));
    }
}
void InterfaceDetailsResult::write(FireboltObject& object) const {
    object.set("name", name);
    if (ssid.has_value()) {
        object.set("ssid", ssid.value());
    }
    if (bssid.has_value()) {
        object.set("bssid", bssid.value());
    }
}

void InterfaceDetailsResult::read(const FireboltObject& object) {
    if (object.has("name")) {
        name = object.get("name");
    }
    if (object.has("ssid")) {
        ssid = object.get("ssid");
    }
    if (object.has("bssid")) {
        bssid = object.get("bssid");
    }
}

void InterfaceStatusChangedPayload::write(FireboltObject& object) const {
    object.set("name", name);
    object.set("enabled", enabled);
    object.set("connected", connected);
    object.set("preferred", preferred);
}

void InterfaceStatusChangedPayload::read(const FireboltObject& object) {
    if (object.has("name")) {
        name = object.get("name");
    }
    if (object.has("enabled")) {
        enabled = object.getBool("enabled");
    }
    if (object.has("connected")) {
        connected = object.getBool("connected");
    }
    if (object.has("preferred")) {
        preferred = object.getBool("preferred");
    }
}
void InterfaceConfigChangedPayload::write(FireboltObject& object) const {
    object.set("interfaceName", interfaceName);
    object.set("ipv4Address", ipv4Address);
    object.set("ipv4DNSAddresses", ipv4DNSAddresses);
    object.set("ipv6Addresses", ipv6Addresses);
    object.set("ipv6DNSAddresses", ipv6DNSAddresses);
}

void InterfaceConfigChangedPayload::read(const FireboltObject& object) {
    if (object.has("interfaceName")) {
        interfaceName = object.get("interfaceName");
    }
    if (object.has("ipv4Address")) {
        ipv4Address = object.get("ipv4Address");
    }
    if (object.has("ipv4DNSAddresses")) {
        ipv4DNSAddresses = object.getStringVector("ipv4DNSAddresses");
    }
    if (object.has("ipv6Addresses")) {
        ipv6Addresses = object.getStringVector("ipv6Addresses");
    }
    if (object.has("ipv6DNSAddresses")) {
        ipv6DNSAddresses = object.getStringVector("ipv6DNSAddresses");
    }
}
void InterfaceDetailsChangedPayload::write(FireboltObject& object) const {
    object.set("name", name);
    if (ssid.has_value()) {
        object.set("ssid", ssid.value());
    }
    if (bssid.has_value()) {
        object.set("bssid", bssid.value());
    }
}

void InterfaceDetailsChangedPayload::read(const FireboltObject& object) {
    if (object.has("name")) {
        name = object.get("name");
    }
    if (object.has("ssid")) {
        ssid = object.get("ssid");
    }
    if (object.has("bssid")) {
        bssid = object.get("bssid");
    }
}


// InterfacesOperation implementation
struct InterfacesOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    std::vector<Interface> parseInterfaces(const std::string& json) const {
        auto node = common::detail::ExtractPayload(json);
        std::vector<Interface> interfaces;
        if (node.is_array()) {
            for (const auto& item : node) {
                FireboltObject obj;
                obj.fromString(item.dump());
                Interface iface{};
                iface.read(obj);
                interfaces.push_back(iface);
            }
        }
        return interfaces;
    }
};

InterfacesOperation::InterfacesOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

InterfacesOperation::~InterfacesOperation() = default;

std::vector<Interface> InterfacesOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseInterfaces(json);
}

void InterfacesOperation::Then(std::function<void(const std::vector<Interface>&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseInterfaces(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void InterfacesOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// InterfaceConfigResultOperation implementation
struct InterfaceConfigResultOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    InterfaceConfigResult parseResult(const std::string& json) const {
        InterfaceConfigResult result{};
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        result.read(obj);
        return result;
    }
};

InterfaceConfigResultOperation::InterfaceConfigResultOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

InterfaceConfigResultOperation::~InterfaceConfigResultOperation() = default;

InterfaceConfigResult InterfaceConfigResultOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseResult(json);
}

void InterfaceConfigResultOperation::Then(std::function<void(const InterfaceConfigResult&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseResult(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void InterfaceConfigResultOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// InterfaceStatisticsResultOperation implementation
struct InterfaceStatisticsResultOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    InterfaceStatisticsResult parseResult(const std::string& json) const {
        InterfaceStatisticsResult result{};
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        result.read(obj);
        return result;
    }
};

InterfaceStatisticsResultOperation::InterfaceStatisticsResultOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

InterfaceStatisticsResultOperation::~InterfaceStatisticsResultOperation() = default;

InterfaceStatisticsResult InterfaceStatisticsResultOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseResult(json);
}

void InterfaceStatisticsResultOperation::Then(std::function<void(const InterfaceStatisticsResult&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseResult(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void InterfaceStatisticsResultOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// InterfaceDetailsResultOperation implementation
struct InterfaceDetailsResultOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    InterfaceDetailsResult parseResult(const std::string& json) const {
        InterfaceDetailsResult result{};
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        result.read(obj);
        return result;
    }
};

InterfaceDetailsResultOperation::InterfaceDetailsResultOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

InterfaceDetailsResultOperation::~InterfaceDetailsResultOperation() = default;

InterfaceDetailsResult InterfaceDetailsResultOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseResult(json);
}

void InterfaceDetailsResultOperation::Then(std::function<void(const InterfaceDetailsResult&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseResult(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void InterfaceDetailsResultOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// InterfaceStatusChangedPayloadSubscription implementation
struct InterfaceStatusChangedPayloadSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}
};

InterfaceStatusChangedPayloadSubscription::InterfaceStatusChangedPayloadSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

InterfaceStatusChangedPayloadSubscription::~InterfaceStatusChangedPayloadSubscription() = default;

InterfaceStatusChangedPayloadSubscription::InterfaceStatusChangedPayloadSubscription(InterfaceStatusChangedPayloadSubscription&&) noexcept = default;
InterfaceStatusChangedPayloadSubscription& InterfaceStatusChangedPayloadSubscription::operator=(InterfaceStatusChangedPayloadSubscription&&) noexcept = default;

bool InterfaceStatusChangedPayloadSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool InterfaceStatusChangedPayloadSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool InterfaceStatusChangedPayloadSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void InterfaceStatusChangedPayloadSubscription::OnEvent(std::function<void(const InterfaceStatusChangedPayload&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(InterfaceStatusChangedPayload{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        InterfaceStatusChangedPayload payload{};
        payload.read(obj);
        callback(payload, false);
    });
}

// InterfaceConfigChangedPayloadSubscription implementation
struct InterfaceConfigChangedPayloadSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}
};

InterfaceConfigChangedPayloadSubscription::InterfaceConfigChangedPayloadSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

InterfaceConfigChangedPayloadSubscription::~InterfaceConfigChangedPayloadSubscription() = default;

InterfaceConfigChangedPayloadSubscription::InterfaceConfigChangedPayloadSubscription(InterfaceConfigChangedPayloadSubscription&&) noexcept = default;
InterfaceConfigChangedPayloadSubscription& InterfaceConfigChangedPayloadSubscription::operator=(InterfaceConfigChangedPayloadSubscription&&) noexcept = default;

bool InterfaceConfigChangedPayloadSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool InterfaceConfigChangedPayloadSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool InterfaceConfigChangedPayloadSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void InterfaceConfigChangedPayloadSubscription::OnEvent(std::function<void(const InterfaceConfigChangedPayload&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(InterfaceConfigChangedPayload{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        InterfaceConfigChangedPayload payload{};
        payload.read(obj);
        callback(payload, false);
    });
}

// InterfaceDetailsChangedPayloadSubscription implementation
struct InterfaceDetailsChangedPayloadSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}
};

InterfaceDetailsChangedPayloadSubscription::InterfaceDetailsChangedPayloadSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

InterfaceDetailsChangedPayloadSubscription::~InterfaceDetailsChangedPayloadSubscription() = default;

InterfaceDetailsChangedPayloadSubscription::InterfaceDetailsChangedPayloadSubscription(InterfaceDetailsChangedPayloadSubscription&&) noexcept = default;
InterfaceDetailsChangedPayloadSubscription& InterfaceDetailsChangedPayloadSubscription::operator=(InterfaceDetailsChangedPayloadSubscription&&) noexcept = default;

bool InterfaceDetailsChangedPayloadSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool InterfaceDetailsChangedPayloadSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool InterfaceDetailsChangedPayloadSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void InterfaceDetailsChangedPayloadSubscription::OnEvent(std::function<void(const InterfaceDetailsChangedPayload&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(InterfaceDetailsChangedPayload{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        InterfaceDetailsChangedPayload payload{};
        payload.read(obj);
        callback(payload, false);
    });
}

struct NRDP::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::extension::nrdp::NRDP::NRDP(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::extension::nrdp::NRDP::~NRDP() = default;

StringOperation firebolt::extension::nrdp::NRDP::Esn()
{
    return StringOperation(m_impl->client->Send("nrdp.esn", "{}"));
}

InterfacesOperation firebolt::extension::nrdp::NRDP::Interfaces()
{
    return InterfacesOperation(m_impl->client->Send("nrdp.interfaces", "{}"));
}

InterfaceConfigResultOperation firebolt::extension::nrdp::NRDP::Interfaceconfig(std::string interfaceName)
{
    FireboltObject request;
    request.set("interfaceName", interfaceName);
    return InterfaceConfigResultOperation(m_impl->client->Send("nrdp.interfaceConfig", request.toString()));
}

InterfaceStatisticsResultOperation firebolt::extension::nrdp::NRDP::Interfacestatistics(std::string interfaceName)
{
    FireboltObject request;
    request.set("interfaceName", interfaceName);
    return InterfaceStatisticsResultOperation(m_impl->client->Send("nrdp.interfaceStatistics", request.toString()));
}

InterfaceDetailsResultOperation firebolt::extension::nrdp::NRDP::Interfacedetails(std::string interfaceName)
{
    FireboltObject request;
    request.set("interfaceName", interfaceName);
    return InterfaceDetailsResultOperation(m_impl->client->Send("nrdp.interfaceDetails", request.toString()));
}

InterfaceStatusChangedPayloadSubscription firebolt::extension::nrdp::NRDP::OnInterfaceStatusChanged(std::function<void(const InterfaceStatusChangedPayload&, bool cancelled)> listener)
{
    return InterfaceStatusChangedPayloadSubscription(m_impl->client->Subscribe("nrdp.onInterfaceStatusChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(InterfaceStatusChangedPayload{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        InterfaceStatusChangedPayload payload{};
        payload.read(obj);
        listener(payload, false);
    }));
}

InterfaceConfigChangedPayloadSubscription firebolt::extension::nrdp::NRDP::OnInterfaceConfigChanged(std::function<void(const InterfaceConfigChangedPayload&, bool cancelled)> listener)
{
    return InterfaceConfigChangedPayloadSubscription(m_impl->client->Subscribe("nrdp.onInterfaceConfigChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(InterfaceConfigChangedPayload{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        InterfaceConfigChangedPayload payload{};
        payload.read(obj);
        listener(payload, false);
    }));
}

InterfaceDetailsChangedPayloadSubscription firebolt::extension::nrdp::NRDP::OnInterfaceDetailsChanged(std::function<void(const InterfaceDetailsChangedPayload&, bool cancelled)> listener)
{
    return InterfaceDetailsChangedPayloadSubscription(m_impl->client->Subscribe("nrdp.onInterfaceDetailsChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(InterfaceDetailsChangedPayload{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        InterfaceDetailsChangedPayload payload{};
        payload.read(obj);
        listener(payload, false);
    }));
}


INRDP& GetNRDPHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(INRDP), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<NRDP>(std::make_shared<NRDP>(client));
    });
    return *static_cast<INRDP*>(instance.get());
}

} // namespace nrdp
} // namespace extension
} // namespace firebolt
