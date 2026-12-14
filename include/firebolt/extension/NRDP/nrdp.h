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

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct InterfaceConfigParams {
    std::string interfaceName;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct InterfaceStatisticsParams {
    std::string interfaceName;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct InterfaceDetailsParams {
    std::string interfaceName;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct InterfaceConfigResult : public FireboltModel<InterfaceConfigResult> {
    std::string ipv4Address;
    std::vector<std::string> ipv4DNSAddresses;
    std::vector<std::string> ipv6Addresses;
    std::vector<std::string> ipv6DNSAddresses;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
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

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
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

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct InterfaceStatisticsResult : public FireboltModel<InterfaceStatisticsResult> {
    std::optional<InterfaceStatisticsResultInterfaceStats> interfaceStats;
    std::optional<InterfaceStatisticsResultWirelessStats> wirelessStats;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct InterfaceDetailsResult : public FireboltModel<InterfaceDetailsResult> {
    std::string name;
    std::optional<std::string> ssid;
    std::optional<std::string> bssid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct InterfaceStatusChangedPayload : public FireboltModel<InterfaceStatusChangedPayload> {
    std::string name;
    bool enabled;
    bool connected;
    bool preferred;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct InterfaceConfigChangedPayload : public FireboltModel<InterfaceConfigChangedPayload> {
    std::string interfaceName;
    std::string ipv4Address;
    std::vector<std::string> ipv4DNSAddresses;
    std::vector<std::string> ipv6Addresses;
    std::vector<std::string> ipv6DNSAddresses;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct InterfaceDetailsChangedPayload : public FireboltModel<InterfaceDetailsChangedPayload> {
    std::string name;
    std::optional<std::string> ssid;
    std::optional<std::string> bssid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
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
    explicit NRDP(core::FireboltClient& client);

    FireboltOperation<std::string> Esn() override;

    FireboltOperation<std::vector<Interface>> Interfaces() override;

    FireboltOperation<InterfaceConfigResult> Interfaceconfig(std::string interfaceName) override;

    FireboltOperation<InterfaceStatisticsResult> Interfacestatistics(std::string interfaceName) override;

    FireboltOperation<InterfaceDetailsResult> Interfacedetails(std::string interfaceName) override;

    FireboltSubscription OnInterfaceStatusChanged(std::function<void(const InterfaceStatusChangedPayload&, bool cancelled)> listener) override;

    FireboltSubscription OnInterfaceConfigChanged(std::function<void(const InterfaceConfigChangedPayload&, bool cancelled)> listener) override;

    FireboltSubscription OnInterfaceDetailsChanged(std::function<void(const InterfaceDetailsChangedPayload&, bool cancelled)> listener) override;

private:
    core::FireboltClient& m_client;
};

INRDP& GetNRDPHandle(core::FireboltClient& client);

} // namespace nrdp
} // namespace extension
} // namespace firebolt
