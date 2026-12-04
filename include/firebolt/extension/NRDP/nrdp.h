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
    std::string txPackets;
    std::string txError;
    std::string txDropped;
    std::string txFifoErrors;
    std::string txCarrierErrors;
    std::string rxPackets;
    std::string rxError;
    std::string rxDropped;
    std::string rxFifoErrors;
    std::string rxFrameErrors;
    std::string linkTxBitRate;
    std::string linkRxBitRate;

    void write(FireboltObject& object) const {
        object.set<std::string>("txPackets", txPackets);
        object.set<std::string>("txError", txError);
        object.set<std::string>("txDropped", txDropped);
        object.set<std::string>("txFifoErrors", txFifoErrors);
        object.set<std::string>("txCarrierErrors", txCarrierErrors);
        object.set<std::string>("rxPackets", rxPackets);
        object.set<std::string>("rxError", rxError);
        object.set<std::string>("rxDropped", rxDropped);
        object.set<std::string>("rxFifoErrors", rxFifoErrors);
        object.set<std::string>("rxFrameErrors", rxFrameErrors);
        object.set<std::string>("linkTxBitRate", linkTxBitRate);
        object.set<std::string>("linkRxBitRate", linkRxBitRate);
    }

    void read(const FireboltObject& object) {
        if (object.has("txPackets")) {
            txPackets = object.get<std::string>("txPackets");
        }
        if (object.has("txError")) {
            txError = object.get<std::string>("txError");
        }
        if (object.has("txDropped")) {
            txDropped = object.get<std::string>("txDropped");
        }
        if (object.has("txFifoErrors")) {
            txFifoErrors = object.get<std::string>("txFifoErrors");
        }
        if (object.has("txCarrierErrors")) {
            txCarrierErrors = object.get<std::string>("txCarrierErrors");
        }
        if (object.has("rxPackets")) {
            rxPackets = object.get<std::string>("rxPackets");
        }
        if (object.has("rxError")) {
            rxError = object.get<std::string>("rxError");
        }
        if (object.has("rxDropped")) {
            rxDropped = object.get<std::string>("rxDropped");
        }
        if (object.has("rxFifoErrors")) {
            rxFifoErrors = object.get<std::string>("rxFifoErrors");
        }
        if (object.has("rxFrameErrors")) {
            rxFrameErrors = object.get<std::string>("rxFrameErrors");
        }
        if (object.has("linkTxBitRate")) {
            linkTxBitRate = object.get<std::string>("linkTxBitRate");
        }
        if (object.has("linkRxBitRate")) {
            linkRxBitRate = object.get<std::string>("linkRxBitRate");
        }
    }
};

struct InterfaceStatisticsResultWirelessStats {
    std::string wirelessFrequency;
    std::string wirelessQuality;
    std::string wirelessSignal;
    std::string wirelessTxBitrate;
    std::string wirelessRxBitrate;
    std::string wirelessInactiveTime;
    std::string wirelessRxBytes;
    std::string wirelessRxPackets;
    std::string wirelessRxDropped;
    std::string wirelessTxBytes;
    std::string wirelessTxPackets;
    std::string wirelessTxRetries;
    std::string wirelessTxFailed;
    std::string wirelessExpectedThroughput;

    void write(FireboltObject& object) const {
        object.set<std::string>("wirelessFrequency", wirelessFrequency);
        object.set<std::string>("wirelessQuality", wirelessQuality);
        object.set<std::string>("wirelessSignal", wirelessSignal);
        object.set<std::string>("wirelessTxBitrate", wirelessTxBitrate);
        object.set<std::string>("wirelessRxBitrate", wirelessRxBitrate);
        object.set<std::string>("wirelessInactiveTime", wirelessInactiveTime);
        object.set<std::string>("wirelessRxBytes", wirelessRxBytes);
        object.set<std::string>("wirelessRxPackets", wirelessRxPackets);
        object.set<std::string>("wirelessRxDropped", wirelessRxDropped);
        object.set<std::string>("wirelessTxBytes", wirelessTxBytes);
        object.set<std::string>("wirelessTxPackets", wirelessTxPackets);
        object.set<std::string>("wirelessTxRetries", wirelessTxRetries);
        object.set<std::string>("wirelessTxFailed", wirelessTxFailed);
        object.set<std::string>("wirelessExpectedThroughput", wirelessExpectedThroughput);
    }

    void read(const FireboltObject& object) {
        if (object.has("wirelessFrequency")) {
            wirelessFrequency = object.get<std::string>("wirelessFrequency");
        }
        if (object.has("wirelessQuality")) {
            wirelessQuality = object.get<std::string>("wirelessQuality");
        }
        if (object.has("wirelessSignal")) {
            wirelessSignal = object.get<std::string>("wirelessSignal");
        }
        if (object.has("wirelessTxBitrate")) {
            wirelessTxBitrate = object.get<std::string>("wirelessTxBitrate");
        }
        if (object.has("wirelessRxBitrate")) {
            wirelessRxBitrate = object.get<std::string>("wirelessRxBitrate");
        }
        if (object.has("wirelessInactiveTime")) {
            wirelessInactiveTime = object.get<std::string>("wirelessInactiveTime");
        }
        if (object.has("wirelessRxBytes")) {
            wirelessRxBytes = object.get<std::string>("wirelessRxBytes");
        }
        if (object.has("wirelessRxPackets")) {
            wirelessRxPackets = object.get<std::string>("wirelessRxPackets");
        }
        if (object.has("wirelessRxDropped")) {
            wirelessRxDropped = object.get<std::string>("wirelessRxDropped");
        }
        if (object.has("wirelessTxBytes")) {
            wirelessTxBytes = object.get<std::string>("wirelessTxBytes");
        }
        if (object.has("wirelessTxPackets")) {
            wirelessTxPackets = object.get<std::string>("wirelessTxPackets");
        }
        if (object.has("wirelessTxRetries")) {
            wirelessTxRetries = object.get<std::string>("wirelessTxRetries");
        }
        if (object.has("wirelessTxFailed")) {
            wirelessTxFailed = object.get<std::string>("wirelessTxFailed");
        }
        if (object.has("wirelessExpectedThroughput")) {
            wirelessExpectedThroughput = object.get<std::string>("wirelessExpectedThroughput");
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

    virtual FireboltOperation<std::vector<Interface>> Interfaces() = 0;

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
