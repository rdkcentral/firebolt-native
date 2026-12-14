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

#include "firebolt/extension/NRDP/nrdp.h"

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace extension {
namespace nrdp {

using common::FireboltObject;

void Interface::write(FireboltObject& object) const {
    object.set<std::string>("name", name);
    object.set<std::string>("type", type);
    object.set<std::string>("protocol", protocol);
    object.set<bool>("enabled", enabled);
    object.set<bool>("connected", connected);
    object.set<bool>("preferred", preferred);
}

void Interface::read(const FireboltObject& object) {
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

void InterfaceConfigParams::write(FireboltObject& object) const {
    object.set<std::string>("interfaceName", interfaceName);
}

void InterfaceConfigParams::read(const FireboltObject& object) {
    if (object.has("interfaceName")) {
        interfaceName = object.get<std::string>("interfaceName");
    }
}
void InterfaceStatisticsParams::write(FireboltObject& object) const {
    object.set<std::string>("interfaceName", interfaceName);
}

void InterfaceStatisticsParams::read(const FireboltObject& object) {
    if (object.has("interfaceName")) {
        interfaceName = object.get<std::string>("interfaceName");
    }
}
void InterfaceDetailsParams::write(FireboltObject& object) const {
    object.set<std::string>("interfaceName", interfaceName);
}

void InterfaceDetailsParams::read(const FireboltObject& object) {
    if (object.has("interfaceName")) {
        interfaceName = object.get<std::string>("interfaceName");
    }
}

void InterfaceConfigResult::write(FireboltObject& object) const {
    object.set<std::string>("ipv4Address", ipv4Address);
    object.set<std::vector<std::string>>("ipv4DNSAddresses", ipv4DNSAddresses);
    object.set<std::vector<std::string>>("ipv6Addresses", ipv6Addresses);
    object.set<std::vector<std::string>>("ipv6DNSAddresses", ipv6DNSAddresses);
}

void InterfaceConfigResult::read(const FireboltObject& object) {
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
void InterfaceStatisticsResultInterfaceStats::write(FireboltObject& object) const {
    object.set<int64_t>("txPackets", txPackets);
    object.set<int64_t>("txError", txError);
    object.set<int64_t>("txDropped", txDropped);
    object.set<int64_t>("txFifoErrors", txFifoErrors);
    object.set<int64_t>("txCarrierErrors", txCarrierErrors);
    object.set<int64_t>("rxPackets", rxPackets);
    object.set<int64_t>("rxError", rxError);
    object.set<int64_t>("rxDropped", rxDropped);
    object.set<int64_t>("rxFifoErrors", rxFifoErrors);
    object.set<int64_t>("rxFrameErrors", rxFrameErrors);
    object.set<int64_t>("linkTxBitRate", linkTxBitRate);
    object.set<int64_t>("linkRxBitRate", linkRxBitRate);
}

void InterfaceStatisticsResultInterfaceStats::read(const FireboltObject& object) {
    if (object.has("txPackets")) {
        txPackets = object.get<int64_t>("txPackets");
    }
    if (object.has("txError")) {
        txError = object.get<int64_t>("txError");
    }
    if (object.has("txDropped")) {
        txDropped = object.get<int64_t>("txDropped");
    }
    if (object.has("txFifoErrors")) {
        txFifoErrors = object.get<int64_t>("txFifoErrors");
    }
    if (object.has("txCarrierErrors")) {
        txCarrierErrors = object.get<int64_t>("txCarrierErrors");
    }
    if (object.has("rxPackets")) {
        rxPackets = object.get<int64_t>("rxPackets");
    }
    if (object.has("rxError")) {
        rxError = object.get<int64_t>("rxError");
    }
    if (object.has("rxDropped")) {
        rxDropped = object.get<int64_t>("rxDropped");
    }
    if (object.has("rxFifoErrors")) {
        rxFifoErrors = object.get<int64_t>("rxFifoErrors");
    }
    if (object.has("rxFrameErrors")) {
        rxFrameErrors = object.get<int64_t>("rxFrameErrors");
    }
    if (object.has("linkTxBitRate")) {
        linkTxBitRate = object.get<int64_t>("linkTxBitRate");
    }
    if (object.has("linkRxBitRate")) {
        linkRxBitRate = object.get<int64_t>("linkRxBitRate");
    }
}

void InterfaceStatisticsResultWirelessStats::write(FireboltObject& object) const {
    object.set<int64_t>("wirelessFrequency", wirelessFrequency);
    object.set<int64_t>("wirelessQuality", wirelessQuality);
    object.set<std::string>("wirelessSignal", wirelessSignal);
    object.set<int64_t>("wirelessTxBitrate", wirelessTxBitrate);
    object.set<int64_t>("wirelessRxBitrate", wirelessRxBitrate);
    object.set<int64_t>("wirelessInactiveTime", wirelessInactiveTime);
    object.set<int64_t>("wirelessRxBytes", wirelessRxBytes);
    object.set<int64_t>("wirelessRxPackets", wirelessRxPackets);
    object.set<int64_t>("wirelessRxDropped", wirelessRxDropped);
    object.set<int64_t>("wirelessTxBytes", wirelessTxBytes);
    object.set<int64_t>("wirelessTxPackets", wirelessTxPackets);
    object.set<int64_t>("wirelessTxRetries", wirelessTxRetries);
    object.set<int64_t>("wirelessTxFailed", wirelessTxFailed);
    object.set<int64_t>("wirelessExpectedThroughput", wirelessExpectedThroughput);
}

void InterfaceStatisticsResultWirelessStats::read(const FireboltObject& object) {
    if (object.has("wirelessFrequency")) {
        wirelessFrequency = object.get<int64_t>("wirelessFrequency");
    }
    if (object.has("wirelessQuality")) {
        wirelessQuality = object.get<int64_t>("wirelessQuality");
    }
    if (object.has("wirelessSignal")) {
        wirelessSignal = object.get<std::string>("wirelessSignal");
    }
    if (object.has("wirelessTxBitrate")) {
        wirelessTxBitrate = object.get<int64_t>("wirelessTxBitrate");
    }
    if (object.has("wirelessRxBitrate")) {
        wirelessRxBitrate = object.get<int64_t>("wirelessRxBitrate");
    }
    if (object.has("wirelessInactiveTime")) {
        wirelessInactiveTime = object.get<int64_t>("wirelessInactiveTime");
    }
    if (object.has("wirelessRxBytes")) {
        wirelessRxBytes = object.get<int64_t>("wirelessRxBytes");
    }
    if (object.has("wirelessRxPackets")) {
        wirelessRxPackets = object.get<int64_t>("wirelessRxPackets");
    }
    if (object.has("wirelessRxDropped")) {
        wirelessRxDropped = object.get<int64_t>("wirelessRxDropped");
    }
    if (object.has("wirelessTxBytes")) {
        wirelessTxBytes = object.get<int64_t>("wirelessTxBytes");
    }
    if (object.has("wirelessTxPackets")) {
        wirelessTxPackets = object.get<int64_t>("wirelessTxPackets");
    }
    if (object.has("wirelessTxRetries")) {
        wirelessTxRetries = object.get<int64_t>("wirelessTxRetries");
    }
    if (object.has("wirelessTxFailed")) {
        wirelessTxFailed = object.get<int64_t>("wirelessTxFailed");
    }
    if (object.has("wirelessExpectedThroughput")) {
        wirelessExpectedThroughput = object.get<int64_t>("wirelessExpectedThroughput");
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
    object.set<std::string>("name", name);
    if (ssid.has_value()) {
        object.set<std::string>("ssid", ssid.value());
    }
    if (bssid.has_value()) {
        object.set<std::string>("bssid", bssid.value());
    }
}

void InterfaceDetailsResult::read(const FireboltObject& object) {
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

void InterfaceStatusChangedPayload::write(FireboltObject& object) const {
    object.set<std::string>("name", name);
    object.set<bool>("enabled", enabled);
    object.set<bool>("connected", connected);
    object.set<bool>("preferred", preferred);
}

void InterfaceStatusChangedPayload::read(const FireboltObject& object) {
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
void InterfaceConfigChangedPayload::write(FireboltObject& object) const {
    object.set<std::string>("interfaceName", interfaceName);
    object.set<std::string>("ipv4Address", ipv4Address);
    object.set<std::vector<std::string>>("ipv4DNSAddresses", ipv4DNSAddresses);
    object.set<std::vector<std::string>>("ipv6Addresses", ipv6Addresses);
    object.set<std::vector<std::string>>("ipv6DNSAddresses", ipv6DNSAddresses);
}

void InterfaceConfigChangedPayload::read(const FireboltObject& object) {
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
void InterfaceDetailsChangedPayload::write(FireboltObject& object) const {
    object.set<std::string>("name", name);
    if (ssid.has_value()) {
        object.set<std::string>("ssid", ssid.value());
    }
    if (bssid.has_value()) {
        object.set<std::string>("bssid", bssid.value());
    }
}

void InterfaceDetailsChangedPayload::read(const FireboltObject& object) {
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

firebolt::extension::nrdp::NRDP::NRDP(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<std::string> firebolt::extension::nrdp::NRDP::Esn()
{
    return m_client.Send<std::string>("nrdp.esn", FireboltObject{});
}

FireboltOperation<std::vector<Interface>> firebolt::extension::nrdp::NRDP::Interfaces()
{
    return m_client.Send<std::vector<Interface>>("nrdp.interfaces", FireboltObject{});
}

FireboltOperation<InterfaceConfigResult> firebolt::extension::nrdp::NRDP::Interfaceconfig(std::string interfaceName)
{
    FireboltObject request;
    request.set<std::string>("interfaceName", interfaceName);
    return m_client.Send<InterfaceConfigResult>("nrdp.interfaceConfig", request);
}

FireboltOperation<InterfaceStatisticsResult> firebolt::extension::nrdp::NRDP::Interfacestatistics(std::string interfaceName)
{
    FireboltObject request;
    request.set<std::string>("interfaceName", interfaceName);
    return m_client.Send<InterfaceStatisticsResult>("nrdp.interfaceStatistics", request);
}

FireboltOperation<InterfaceDetailsResult> firebolt::extension::nrdp::NRDP::Interfacedetails(std::string interfaceName)
{
    FireboltObject request;
    request.set<std::string>("interfaceName", interfaceName);
    return m_client.Send<InterfaceDetailsResult>("nrdp.interfaceDetails", request);
}

FireboltSubscription firebolt::extension::nrdp::NRDP::OnInterfaceStatusChanged(std::function<void(const InterfaceStatusChangedPayload&, bool cancelled)> listener)
{
    return m_client.Subscribe<InterfaceStatusChangedPayload>("nrdp.onInterfaceStatusChanged", [listener](const InterfaceStatusChangedPayload& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::extension::nrdp::NRDP::OnInterfaceConfigChanged(std::function<void(const InterfaceConfigChangedPayload&, bool cancelled)> listener)
{
    return m_client.Subscribe<InterfaceConfigChangedPayload>("nrdp.onInterfaceConfigChanged", [listener](const InterfaceConfigChangedPayload& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::extension::nrdp::NRDP::OnInterfaceDetailsChanged(std::function<void(const InterfaceDetailsChangedPayload&, bool cancelled)> listener)
{
    return m_client.Subscribe<InterfaceDetailsChangedPayload>("nrdp.onInterfaceDetailsChanged", [listener](const InterfaceDetailsChangedPayload& value, bool cancelled) {
        listener(value, cancelled);
    });
}


INRDP& GetNRDPHandle(core::FireboltClient& client)
{
    return client.GetInterface<NRDP>();
}

} // namespace nrdp
} // namespace extension
} // namespace firebolt
