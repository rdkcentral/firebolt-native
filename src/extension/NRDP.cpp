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
    object.set("name", name);
    object.set("type", type);
    object.set("protocol", protocol);
    object.set("enabled", enabled);
    object.set("connected", connected);
    object.set("preferred", preferred);
}

void Interface::read(const FireboltObject& object) {
    if (object.has("name")) {
        name = object.get("name");
    }
    if (object.has("type")) {
        type = object.get("type");
    }
    if (object.has("protocol")) {
        protocol = object.get("protocol");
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

void InterfaceConfigParams::write(FireboltObject& object) const {
    object.set("interfaceName", interfaceName);
}

void InterfaceConfigParams::read(const FireboltObject& object) {
    if (object.has("interfaceName")) {
        interfaceName = object.get("interfaceName");
    }
}
void InterfaceStatisticsParams::write(FireboltObject& object) const {
    object.set("interfaceName", interfaceName);
}

void InterfaceStatisticsParams::read(const FireboltObject& object) {
    if (object.has("interfaceName")) {
        interfaceName = object.get("interfaceName");
    }
}
void InterfaceDetailsParams::write(FireboltObject& object) const {
    object.set("interfaceName", interfaceName);
}

void InterfaceDetailsParams::read(const FireboltObject& object) {
    if (object.has("interfaceName")) {
        interfaceName = object.get("interfaceName");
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
        txPackets = object.getInt64("txPackets");
    }
    if (object.has("txError")) {
        txError = object.getInt64("txError");
    }
    if (object.has("txDropped")) {
        txDropped = object.getInt64("txDropped");
    }
    if (object.has("txFifoErrors")) {
        txFifoErrors = object.getInt64("txFifoErrors");
    }
    if (object.has("txCarrierErrors")) {
        txCarrierErrors = object.getInt64("txCarrierErrors");
    }
    if (object.has("rxPackets")) {
        rxPackets = object.getInt64("rxPackets");
    }
    if (object.has("rxError")) {
        rxError = object.getInt64("rxError");
    }
    if (object.has("rxDropped")) {
        rxDropped = object.getInt64("rxDropped");
    }
    if (object.has("rxFifoErrors")) {
        rxFifoErrors = object.getInt64("rxFifoErrors");
    }
    if (object.has("rxFrameErrors")) {
        rxFrameErrors = object.getInt64("rxFrameErrors");
    }
    if (object.has("linkTxBitRate")) {
        linkTxBitRate = object.getInt64("linkTxBitRate");
    }
    if (object.has("linkRxBitRate")) {
        linkRxBitRate = object.getInt64("linkRxBitRate");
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
        wirelessFrequency = object.getInt64("wirelessFrequency");
    }
    if (object.has("wirelessQuality")) {
        wirelessQuality = object.getInt64("wirelessQuality");
    }
    if (object.has("wirelessSignal")) {
        wirelessSignal = object.get("wirelessSignal");
    }
    if (object.has("wirelessTxBitrate")) {
        wirelessTxBitrate = object.getInt64("wirelessTxBitrate");
    }
    if (object.has("wirelessRxBitrate")) {
        wirelessRxBitrate = object.getInt64("wirelessRxBitrate");
    }
    if (object.has("wirelessInactiveTime")) {
        wirelessInactiveTime = object.getInt64("wirelessInactiveTime");
    }
    if (object.has("wirelessRxBytes")) {
        wirelessRxBytes = object.getInt64("wirelessRxBytes");
    }
    if (object.has("wirelessRxPackets")) {
        wirelessRxPackets = object.getInt64("wirelessRxPackets");
    }
    if (object.has("wirelessRxDropped")) {
        wirelessRxDropped = object.getInt64("wirelessRxDropped");
    }
    if (object.has("wirelessTxBytes")) {
        wirelessTxBytes = object.getInt64("wirelessTxBytes");
    }
    if (object.has("wirelessTxPackets")) {
        wirelessTxPackets = object.getInt64("wirelessTxPackets");
    }
    if (object.has("wirelessTxRetries")) {
        wirelessTxRetries = object.getInt64("wirelessTxRetries");
    }
    if (object.has("wirelessTxFailed")) {
        wirelessTxFailed = object.getInt64("wirelessTxFailed");
    }
    if (object.has("wirelessExpectedThroughput")) {
        wirelessExpectedThroughput = object.getInt64("wirelessExpectedThroughput");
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
    request.set("interfaceName", interfaceName);
    return m_client.Send<InterfaceConfigResult>("nrdp.interfaceConfig", request);
}

FireboltOperation<InterfaceStatisticsResult> firebolt::extension::nrdp::NRDP::Interfacestatistics(std::string interfaceName)
{
    FireboltObject request;
    request.set("interfaceName", interfaceName);
    return m_client.Send<InterfaceStatisticsResult>("nrdp.interfaceStatistics", request);
}

FireboltOperation<InterfaceDetailsResult> firebolt::extension::nrdp::NRDP::Interfacedetails(std::string interfaceName)
{
    FireboltObject request;
    request.set("interfaceName", interfaceName);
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
