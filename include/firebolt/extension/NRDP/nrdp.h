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

struct Interface : public FireboltModel<Interface> {
    std::string name;
    std::string type;
    std::string protocol;
    bool enabled;
    bool connected;
    bool preferred;

    void write(FireboltObject& object) const {
        object.set<std::string>("name", name);
        object.set<std::string>("type", type);
        object.set<std::string>("protocol", protocol);
        object.set<bool>("enabled", enabled);
        object.set<bool>("connected", connected);
        object.set<bool>("preferred", preferred);
    }

    void read(const FireboltObject& object) {
        if (object.has("name")) {
            name = object.get<std::string>("name");
        }
        if (object.has("type")) {
            type = object.get<std::string>("type");
        }
        if (object.has("protocol")) {
            protocol = object.get<std::string>("protocol");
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
    uint64_t txPackets;
    uint64_t txError;
    uint64_t txDropped;
    uint64_t txFifoErrors;
    uint64_t txCarrierErrors;
    uint64_t rxPackets;
    uint64_t rxError;
    uint64_t rxDropped;
    uint64_t rxFifoErrors;
    uint64_t rxFrameErrors;
    uint64_t linkTxBitRate;
    uint64_t linkRxBitRate;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("txPackets", txPackets);
        object.set<uint64_t>("txError", txError);
        object.set<uint64_t>("txDropped", txDropped);
        object.set<uint64_t>("txFifoErrors", txFifoErrors);
        object.set<uint64_t>("txCarrierErrors", txCarrierErrors);
        object.set<uint64_t>("rxPackets", rxPackets);
        object.set<uint64_t>("rxError", rxError);
        object.set<uint64_t>("rxDropped", rxDropped);
        object.set<uint64_t>("rxFifoErrors", rxFifoErrors);
        object.set<uint64_t>("rxFrameErrors", rxFrameErrors);
        object.set<uint64_t>("linkTxBitRate", linkTxBitRate);
        object.set<uint64_t>("linkRxBitRate", linkRxBitRate);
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
    uint64_t wirelessFrequency;
    uint64_t wirelessQuality;
    std::string wirelessSignal;
    uint64_t wirelessTxBitrate;
    uint64_t wirelessRxBitrate;
    uint64_t wirelessInactiveTime;
    uint64_t wirelessRxBytes;
    uint64_t wirelessRxPackets;
    uint64_t wirelessRxDropped;
    uint64_t wirelessTxBytes;
    uint64_t wirelessTxPackets;
    uint64_t wirelessTxRetries;
    uint64_t wirelessTxFailed;
    uint64_t wirelessExpectedThroughput;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("wirelessFrequency", wirelessFrequency);
        object.set<uint64_t>("wirelessQuality", wirelessQuality);
        object.set<std::string>("wirelessSignal", wirelessSignal);
        object.set<uint64_t>("wirelessTxBitrate", wirelessTxBitrate);
        object.set<uint64_t>("wirelessRxBitrate", wirelessRxBitrate);
        object.set<uint64_t>("wirelessInactiveTime", wirelessInactiveTime);
        object.set<uint64_t>("wirelessRxBytes", wirelessRxBytes);
        object.set<uint64_t>("wirelessRxPackets", wirelessRxPackets);
        object.set<uint64_t>("wirelessRxDropped", wirelessRxDropped);
        object.set<uint64_t>("wirelessTxBytes", wirelessTxBytes);
        object.set<uint64_t>("wirelessTxPackets", wirelessTxPackets);
        object.set<uint64_t>("wirelessTxRetries", wirelessTxRetries);
        object.set<uint64_t>("wirelessTxFailed", wirelessTxFailed);
        object.set<uint64_t>("wirelessExpectedThroughput", wirelessExpectedThroughput);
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
            interfaceStats.emplace().read(object.getObject("interfaceStats"));
        }
        if (object.has("wirelessStats")) {
            wirelessStats.emplace().read(object.getObject("wirelessStats"));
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
struct InterfaceConfigChangedPayload : public FireboltModel<InterfaceConfigChangedPayload> {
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

    virtual FireboltOperation<std::vector<Interface>> Interfaces() = 0;

    virtual FireboltOperation<InterfaceConfigResult> Interfaceconfig(std::string interfaceName) = 0;

    virtual FireboltOperation<InterfaceStatisticsResult> Interfacestatistics(std::string interfaceName) = 0;

    virtual FireboltOperation<InterfaceDetailsResult> Interfacedetails(std::string interfaceName) = 0;

virtual FireboltSubscription OnInterfaceStatusChanged(std::function<void(const InterfaceStatusChangedPayload&, bool cancelled)> listener) = 0;

virtual FireboltSubscription OnInterfaceConfigChanged(std::function<void(const InterfaceConfigChangedPayload&, bool cancelled)> listener) = 0;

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

    FireboltOperation<std::vector<Interface>> Interfaces() override
    {{
        return m_client.Send<std::vector<Interface>>("nrdp.interfaces", FireboltObject{});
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

    FireboltSubscription OnInterfaceConfigChanged(std::function<void(const InterfaceConfigChangedPayload&, bool cancelled)> listener) override
    {{
        return m_client.Subscribe<InterfaceConfigChangedPayload>("nrdp.onInterfaceConfigChanged", [listener](const InterfaceConfigChangedPayload& value, bool cancelled) {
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
