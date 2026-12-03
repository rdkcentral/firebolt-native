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
namespace extension {
namespace nrdp {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class InterfaceType {
    Ethernet,  // Wired Ethernet interface
    Wifi,  // Wireless WiFi interface
};

enum class InterfaceProtocol {
    Unknown,  // Unknown protocol
    _100base_tx,  // 100Base-TX Ethernet
    _1000base_t,  // 1000Base-T Gigabit Ethernet
    _802_11ac,  // 802.11ac WiFi
    _802_11ax,  // 802.11ax WiFi
    _802_11be,  // 802.11be WiFi
};

inline static std::string InterfaceTypeToString(InterfaceType value) {
    switch (value) {
        case InterfaceType::Ethernet: return "ethernet";
        case InterfaceType::Wifi: return "wifi";
    }
    return "ethernet";  // default
}

inline static InterfaceType InterfaceTypeFromString(const std::string& str) {
    if (str == "ethernet") return InterfaceType::Ethernet;
    if (str == "wifi") return InterfaceType::Wifi;
    return InterfaceType::Ethernet;  // default
}

inline static std::string InterfaceProtocolToString(InterfaceProtocol value) {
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

inline static InterfaceProtocol InterfaceProtocolFromString(const std::string& str) {
    if (str == "unknown") return InterfaceProtocol::Unknown;
    if (str == "100base_tx") return InterfaceProtocol::_100base_tx;
    if (str == "1000base_t") return InterfaceProtocol::_1000base_t;
    if (str == "802_11ac") return InterfaceProtocol::_802_11ac;
    if (str == "802_11ax") return InterfaceProtocol::_802_11ax;
    if (str == "802_11be") return InterfaceProtocol::_802_11be;
    return InterfaceProtocol::Unknown;  // default
}

struct InterfaceConfigParams {
    std::string interfaceName;

    void write(FireboltObject& object) const {
        object.set<std::string>("interfaceName", interfaceName);
    }

    void read(const FireboltObject& object) {
        if (object.has("interfaceName")) {
            interfaceName = object.get<std::string>("interfaceName");
        }
    }
};
struct InterfaceStatisticsParams {
    std::string interfaceName;

    void write(FireboltObject& object) const {
        object.set<std::string>("interfaceName", interfaceName);
    }

    void read(const FireboltObject& object) {
        if (object.has("interfaceName")) {
            interfaceName = object.get<std::string>("interfaceName");
        }
    }
};
struct InterfaceDetailsParams {
    std::string interfaceName;

    void write(FireboltObject& object) const {
        object.set<std::string>("interfaceName", interfaceName);
    }

    void read(const FireboltObject& object) {
        if (object.has("interfaceName")) {
            interfaceName = object.get<std::string>("interfaceName");
        }
    }
};

struct InterfaceConfigResult : public FireboltModel<InterfaceConfigResult> {
    std::string ipv4Address;
    std::vector<std::string> ipv4DNSAddresses;
    std::vector<std::string> ipv6Addresses;
    std::vector<std::string> ipv6DNSAddresses;

    void write(FireboltObject& object) const {
        object.set<std::string>("ipv4Address", ipv4Address);
        object.set<std::vector<std::string>>("ipv4DNSAddresses", ipv4DNSAddresses);
        object.set<std::vector<std::string>>("ipv6Addresses", ipv6Addresses);
        object.set<std::vector<std::string>>("ipv6DNSAddresses", ipv6DNSAddresses);
    }

    void read(const FireboltObject& object) {
        if (object.has("ipv4Address")) {
            ipv4Address = object.get<std::string>("ipv4Address");
        }
        if (object.has("ipv4DNSAddresses")) {
            ipv4DNSAddresses = object.get<std::vector<std::string>>("ipv4DNSAddresses");
        }
        if (object.has("ipv6Addresses")) {
            ipv6Addresses = object.get<std::vector<std::string>>("ipv6Addresses");
        }
        if (object.has("ipv6DNSAddresses")) {
            ipv6DNSAddresses = object.get<std::vector<std::string>>("ipv6DNSAddresses");
        }
    }
};
struct InterfaceStatisticsResultInterfaceStats {
    std::optional<uint64_t> txPackets;
    std::optional<uint64_t> txError;
    std::optional<uint64_t> txDropped;
    std::optional<uint64_t> txFifoErrors;
    std::optional<uint64_t> txCarrierErrors;
    std::optional<uint64_t> rxPackets;
    std::optional<uint64_t> rxError;
    std::optional<uint64_t> rxDropped;
    std::optional<uint64_t> rxFifoErrors;
    std::optional<uint64_t> rxFrameErrors;
    std::optional<uint64_t> linkTxBitRate;
    std::optional<uint64_t> linkRxBitRate;

    void write(FireboltObject& object) const {
        if (txPackets.has_value()) {
            object.set<uint64_t>("txPackets", txPackets.value());
        }
        if (txError.has_value()) {
            object.set<uint64_t>("txError", txError.value());
        }
        if (txDropped.has_value()) {
            object.set<uint64_t>("txDropped", txDropped.value());
        }
        if (txFifoErrors.has_value()) {
            object.set<uint64_t>("txFifoErrors", txFifoErrors.value());
        }
        if (txCarrierErrors.has_value()) {
            object.set<uint64_t>("txCarrierErrors", txCarrierErrors.value());
        }
        if (rxPackets.has_value()) {
            object.set<uint64_t>("rxPackets", rxPackets.value());
        }
        if (rxError.has_value()) {
            object.set<uint64_t>("rxError", rxError.value());
        }
        if (rxDropped.has_value()) {
            object.set<uint64_t>("rxDropped", rxDropped.value());
        }
        if (rxFifoErrors.has_value()) {
            object.set<uint64_t>("rxFifoErrors", rxFifoErrors.value());
        }
        if (rxFrameErrors.has_value()) {
            object.set<uint64_t>("rxFrameErrors", rxFrameErrors.value());
        }
        if (linkTxBitRate.has_value()) {
            object.set<uint64_t>("linkTxBitRate", linkTxBitRate.value());
        }
        if (linkRxBitRate.has_value()) {
            object.set<uint64_t>("linkRxBitRate", linkRxBitRate.value());
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("txPackets")) {
            txPackets = object.get<uint64_t>("txPackets");
        }
        if (object.has("txError")) {
            txError = object.get<uint64_t>("txError");
        }
        if (object.has("txDropped")) {
            txDropped = object.get<uint64_t>("txDropped");
        }
        if (object.has("txFifoErrors")) {
            txFifoErrors = object.get<uint64_t>("txFifoErrors");
        }
        if (object.has("txCarrierErrors")) {
            txCarrierErrors = object.get<uint64_t>("txCarrierErrors");
        }
        if (object.has("rxPackets")) {
            rxPackets = object.get<uint64_t>("rxPackets");
        }
        if (object.has("rxError")) {
            rxError = object.get<uint64_t>("rxError");
        }
        if (object.has("rxDropped")) {
            rxDropped = object.get<uint64_t>("rxDropped");
        }
        if (object.has("rxFifoErrors")) {
            rxFifoErrors = object.get<uint64_t>("rxFifoErrors");
        }
        if (object.has("rxFrameErrors")) {
            rxFrameErrors = object.get<uint64_t>("rxFrameErrors");
        }
        if (object.has("linkTxBitRate")) {
            linkTxBitRate = object.get<uint64_t>("linkTxBitRate");
        }
        if (object.has("linkRxBitRate")) {
            linkRxBitRate = object.get<uint64_t>("linkRxBitRate");
        }
    }
};

struct InterfaceStatisticsResultWirelessStats {
    std::optional<uint64_t> wirelessFrequency;
    std::optional<uint64_t> wirelessQuality;
    std::optional<std::string> wirelessSignal;
    std::optional<uint64_t> wirelessTxBitrate;
    std::optional<uint64_t> wirelessRxBitrate;
    std::optional<uint64_t> wirelessInactiveTime;
    std::optional<uint64_t> wirelessRxBytes;
    std::optional<uint64_t> wirelessRxPackets;
    std::optional<uint64_t> wirelessRxDropped;
    std::optional<uint64_t> wirelessTxBytes;
    std::optional<uint64_t> wirelessTxPackets;
    std::optional<uint64_t> wirelessTxRetries;
    std::optional<uint64_t> wirelessTxFailed;
    std::optional<uint64_t> wirelessExpectedThroughput;

    void write(FireboltObject& object) const {
        if (wirelessFrequency.has_value()) {
            object.set<uint64_t>("wirelessFrequency", wirelessFrequency.value());
        }
        if (wirelessQuality.has_value()) {
            object.set<uint64_t>("wirelessQuality", wirelessQuality.value());
        }
        if (wirelessSignal.has_value()) {
            object.set<std::string>("wirelessSignal", wirelessSignal.value());
        }
        if (wirelessTxBitrate.has_value()) {
            object.set<uint64_t>("wirelessTxBitrate", wirelessTxBitrate.value());
        }
        if (wirelessRxBitrate.has_value()) {
            object.set<uint64_t>("wirelessRxBitrate", wirelessRxBitrate.value());
        }
        if (wirelessInactiveTime.has_value()) {
            object.set<uint64_t>("wirelessInactiveTime", wirelessInactiveTime.value());
        }
        if (wirelessRxBytes.has_value()) {
            object.set<uint64_t>("wirelessRxBytes", wirelessRxBytes.value());
        }
        if (wirelessRxPackets.has_value()) {
            object.set<uint64_t>("wirelessRxPackets", wirelessRxPackets.value());
        }
        if (wirelessRxDropped.has_value()) {
            object.set<uint64_t>("wirelessRxDropped", wirelessRxDropped.value());
        }
        if (wirelessTxBytes.has_value()) {
            object.set<uint64_t>("wirelessTxBytes", wirelessTxBytes.value());
        }
        if (wirelessTxPackets.has_value()) {
            object.set<uint64_t>("wirelessTxPackets", wirelessTxPackets.value());
        }
        if (wirelessTxRetries.has_value()) {
            object.set<uint64_t>("wirelessTxRetries", wirelessTxRetries.value());
        }
        if (wirelessTxFailed.has_value()) {
            object.set<uint64_t>("wirelessTxFailed", wirelessTxFailed.value());
        }
        if (wirelessExpectedThroughput.has_value()) {
            object.set<uint64_t>("wirelessExpectedThroughput", wirelessExpectedThroughput.value());
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("wirelessFrequency")) {
            wirelessFrequency = object.get<uint64_t>("wirelessFrequency");
        }
        if (object.has("wirelessQuality")) {
            wirelessQuality = object.get<uint64_t>("wirelessQuality");
        }
        if (object.has("wirelessSignal")) {
            wirelessSignal = object.get<std::string>("wirelessSignal");
        }
        if (object.has("wirelessTxBitrate")) {
            wirelessTxBitrate = object.get<uint64_t>("wirelessTxBitrate");
        }
        if (object.has("wirelessRxBitrate")) {
            wirelessRxBitrate = object.get<uint64_t>("wirelessRxBitrate");
        }
        if (object.has("wirelessInactiveTime")) {
            wirelessInactiveTime = object.get<uint64_t>("wirelessInactiveTime");
        }
        if (object.has("wirelessRxBytes")) {
            wirelessRxBytes = object.get<uint64_t>("wirelessRxBytes");
        }
        if (object.has("wirelessRxPackets")) {
            wirelessRxPackets = object.get<uint64_t>("wirelessRxPackets");
        }
        if (object.has("wirelessRxDropped")) {
            wirelessRxDropped = object.get<uint64_t>("wirelessRxDropped");
        }
        if (object.has("wirelessTxBytes")) {
            wirelessTxBytes = object.get<uint64_t>("wirelessTxBytes");
        }
        if (object.has("wirelessTxPackets")) {
            wirelessTxPackets = object.get<uint64_t>("wirelessTxPackets");
        }
        if (object.has("wirelessTxRetries")) {
            wirelessTxRetries = object.get<uint64_t>("wirelessTxRetries");
        }
        if (object.has("wirelessTxFailed")) {
            wirelessTxFailed = object.get<uint64_t>("wirelessTxFailed");
        }
        if (object.has("wirelessExpectedThroughput")) {
            wirelessExpectedThroughput = object.get<uint64_t>("wirelessExpectedThroughput");
        }
    }
};

struct InterfaceStatisticsResult : public FireboltModel<InterfaceStatisticsResult> {
    std::optional<InterfaceStatisticsResultInterfaceStats> interfaceStats;
    std::optional<InterfaceStatisticsResultWirelessStats> wirelessStats;

    void write(FireboltObject& object) const {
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

    void read(const FireboltObject& object) {
        if (object.has("interfaceStats")) {
            interfaceStats.value().read(object.getObject("interfaceStats"));
        }
        if (object.has("wirelessStats")) {
            wirelessStats.value().read(object.getObject("wirelessStats"));
        }
    }
};
struct InterfaceDetailsResult : public FireboltModel<InterfaceDetailsResult> {
    std::string name;
    std::optional<std::string> ssid;
    std::optional<std::string> bssid;

    void write(FireboltObject& object) const {
        object.set<std::string>("name", name);
        if (ssid.has_value()) {
            object.set<std::string>("ssid", ssid.value());
        }
        if (bssid.has_value()) {
            object.set<std::string>("bssid", bssid.value());
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("name")) {
            name = object.get<std::string>("name");
        }
        if (object.has("ssid")) {
            ssid = object.get<std::string>("ssid");
        }
        if (object.has("bssid")) {
            bssid = object.get<std::string>("bssid");
        }
    }
};

struct InterfaceStatusChangedPayload : public FireboltModel<InterfaceStatusChangedPayload> {
    std::string name;
    bool enabled;
    bool connected;
    bool preferred;

    void write(FireboltObject& object) const {
        object.set<std::string>("name", name);
        object.set<bool>("enabled", enabled);
        object.set<bool>("connected", connected);
        object.set<bool>("preferred", preferred);
    }

    void read(const FireboltObject& object) {
        if (object.has("name")) {
            name = object.get<std::string>("name");
        }
        if (object.has("enabled")) {
            enabled = object.get<bool>("enabled");
        }
        if (object.has("connected")) {
            connected = object.get<bool>("connected");
        }
        if (object.has("preferred")) {
            preferred = object.get<bool>("preferred");
        }
    }
};
struct InterfaceCfigChangedPayload : public FireboltModel<InterfaceCfigChangedPayload> {
    std::string interfaceName;
    std::string ipv4Address;
    std::vector<std::string> ipv4DNSAddresses;
    std::vector<std::string> ipv6Addresses;
    std::vector<std::string> ipv6DNSAddresses;

    void write(FireboltObject& object) const {
        object.set<std::string>("interfaceName", interfaceName);
        object.set<std::string>("ipv4Address", ipv4Address);
        object.set<std::vector<std::string>>("ipv4DNSAddresses", ipv4DNSAddresses);
        object.set<std::vector<std::string>>("ipv6Addresses", ipv6Addresses);
        object.set<std::vector<std::string>>("ipv6DNSAddresses", ipv6DNSAddresses);
    }

    void read(const FireboltObject& object) {
        if (object.has("interfaceName")) {
            interfaceName = object.get<std::string>("interfaceName");
        }
        if (object.has("ipv4Address")) {
            ipv4Address = object.get<std::string>("ipv4Address");
        }
        if (object.has("ipv4DNSAddresses")) {
            ipv4DNSAddresses = object.get<std::vector<std::string>>("ipv4DNSAddresses");
        }
        if (object.has("ipv6Addresses")) {
            ipv6Addresses = object.get<std::vector<std::string>>("ipv6Addresses");
        }
        if (object.has("ipv6DNSAddresses")) {
            ipv6DNSAddresses = object.get<std::vector<std::string>>("ipv6DNSAddresses");
        }
    }
};
struct InterfaceDetailsChangedPayload : public FireboltModel<InterfaceDetailsChangedPayload> {
    std::string name;
    std::optional<std::string> ssid;
    std::optional<std::string> bssid;

    void write(FireboltObject& object) const {
        object.set<std::string>("name", name);
        if (ssid.has_value()) {
            object.set<std::string>("ssid", ssid.value());
        }
        if (bssid.has_value()) {
            object.set<std::string>("bssid", bssid.value());
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("name")) {
            name = object.get<std::string>("name");
        }
        if (object.has("ssid")) {
            ssid = object.get<std::string>("ssid");
        }
        if (object.has("bssid")) {
            bssid = object.get<std::string>("bssid");
        }
    }
};


class INRDP {
public:
    virtual ~INRDP() = default;

    virtual FireboltOperation<std::string> Esn() = 0;

    virtual FireboltOperation<std::vector<FireboltObject>> Interfaces() = 0;

    virtual FireboltOperation<InterfaceConfigResult> Interfaceconfig(std::string interfaceName) = 0;

    virtual FireboltOperation<InterfaceStatisticsResult> Interfacestatistics(std::string interfaceName) = 0;

    virtual FireboltOperation<InterfaceDetailsResult> Interfacedetails(std::string interfaceName) = 0;

virtual FireboltSubscription OnInterfaceStatusChanged(std::function<void(const InterfaceStatusChangedPayload&, bool cancelled)> listener) = 0;

virtual FireboltSubscription OnInterfaceConfigChanged(std::function<void(const InterfaceCfigChangedPayload&, bool cancelled)> listener) = 0;

virtual FireboltSubscription OnInterfaceDetailsChanged(std::function<void(const InterfaceDetailsChangedPayload&, bool cancelled)> listener) = 0;

};

class NRDP : public INRDP {
public:
    explicit NRDP(core::FireboltClient& client)
        : m_client(client)
    {{
    }}

    FireboltOperation<std::string> Esn() override
    {{
        return m_client.Send<std::string>("nrdp.esn", FireboltObject{});
    }}

    FireboltOperation<std::vector<FireboltObject>> Interfaces() override
    {{
        return m_client.Send<std::vector<FireboltObject>>("nrdp.interfaces", FireboltObject{});
    }}

    FireboltOperation<InterfaceConfigResult> Interfaceconfig(std::string interfaceName) override
    {{
        InterfaceConfigParams params;
        params.interfaceName = interfaceName;
        FireboltObject request;
        params.write(request);
        return m_client.Send<InterfaceConfigResult>("nrdp.interfaceConfig", request);
    }}

    FireboltOperation<InterfaceStatisticsResult> Interfacestatistics(std::string interfaceName) override
    {{
        InterfaceStatisticsParams params;
        params.interfaceName = interfaceName;
        FireboltObject request;
        params.write(request);
        return m_client.Send<InterfaceStatisticsResult>("nrdp.interfaceStatistics", request);
    }}

    FireboltOperation<InterfaceDetailsResult> Interfacedetails(std::string interfaceName) override
    {{
        InterfaceDetailsParams params;
        params.interfaceName = interfaceName;
        FireboltObject request;
        params.write(request);
        return m_client.Send<InterfaceDetailsResult>("nrdp.interfaceDetails", request);
    }}

    FireboltSubscription OnInterfaceStatusChanged(std::function<void(const InterfaceStatusChangedPayload&, bool cancelled)> listener) override
    {{
        return m_client.Subscribe<InterfaceStatusChangedPayload>("nrdp.onInterfaceStatusChanged", [listener](const InterfaceStatusChangedPayload& value, bool cancelled) {
            listener(value, cancelled);
        });
    }}

    FireboltSubscription OnInterfaceConfigChanged(std::function<void(const InterfaceCfigChangedPayload&, bool cancelled)> listener) override
    {{
        return m_client.Subscribe<InterfaceCfigChangedPayload>("nrdp.onInterfaceConfigChanged", [listener](const InterfaceCfigChangedPayload& value, bool cancelled) {
            listener(value, cancelled);
        });
    }}

    FireboltSubscription OnInterfaceDetailsChanged(std::function<void(const InterfaceDetailsChangedPayload&, bool cancelled)> listener) override
    {{
        return m_client.Subscribe<InterfaceDetailsChangedPayload>("nrdp.onInterfaceDetailsChanged", [listener](const InterfaceDetailsChangedPayload& value, bool cancelled) {
            listener(value, cancelled);
        });
    }}

private:
    core::FireboltClient& m_client;
};

inline INRDP& NRDPInterface(core::FireboltClient& client)
{
    return client.GetInterface<NRDP>();
}

} // namespace nrdp
} // namespace extension
} // namespace firebolt
