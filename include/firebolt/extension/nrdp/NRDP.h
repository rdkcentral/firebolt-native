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
#include <firebolt/common/operations/StringOperation.h>

namespace firebolt {
namespace extension {
namespace nrdp {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::StringOperation;

// Primitive type definition
using FireboltString = std::string;

enum class InterfaceType {
    Ethernet,  // Ethernet interface
    Wifi,  // WiFi interface
};

std::string InterfaceTypeToString(InterfaceType value);
InterfaceType InterfaceTypeFromString(const std::string& str);

enum class InterfaceProtocol {
    Unknown,  // Unknown protocol
    _100base_tx,  // 100BASE-TX
    _1000base_t,  // 1000BASE-T
    _802_11ac,  // 802.11ac
    _802_11ax,  // 802.11ax
    _802_11be,  // 802.11be
};

std::string InterfaceProtocolToString(InterfaceProtocol value);
InterfaceProtocol InterfaceProtocolFromString(const std::string& str);

struct Interface {
    std::string name;
    InterfaceType type;
    InterfaceProtocol protocol;
    bool enabled;
    bool connected;
    bool preferred;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct InterfaceConfigResult {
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

struct InterfaceStatisticsResult {
    std::optional<InterfaceStatisticsResultInterfaceStats> interfaceStats;
    std::optional<InterfaceStatisticsResultWirelessStats> wirelessStats;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct InterfaceDetailsResult {
    std::string name;
    std::optional<std::string> ssid;
    std::optional<std::string> bssid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct InterfaceStatusChangedPayload {
    std::string name;
    bool enabled;
    bool connected;
    bool preferred;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct InterfaceConfigChangedPayload {
    std::string interfaceName;
    std::string ipv4Address;
    std::vector<std::string> ipv4DNSAddresses;
    std::vector<std::string> ipv6Addresses;
    std::vector<std::string> ipv6DNSAddresses;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct InterfaceDetailsChangedPayload {
    std::string name;
    std::optional<std::string> ssid;
    std::optional<std::string> bssid;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};


// Custom operation for the interfaces list
class InterfacesOperation {
public:
    explicit InterfacesOperation(FireboltOperation op);
    ~InterfacesOperation();

    InterfacesOperation(const InterfacesOperation&) = delete;
    InterfacesOperation& operator=(const InterfacesOperation&) = delete;

    InterfacesOperation(InterfacesOperation&&) noexcept = default;
    InterfacesOperation& operator=(InterfacesOperation&&) noexcept = default;

    std::vector<Interface> Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const std::vector<Interface>&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

// Custom operation for interfaceConfig result
class InterfaceConfigResultOperation {
public:
    explicit InterfaceConfigResultOperation(FireboltOperation op);
    ~InterfaceConfigResultOperation();

    InterfaceConfigResultOperation(const InterfaceConfigResultOperation&) = delete;
    InterfaceConfigResultOperation& operator=(const InterfaceConfigResultOperation&) = delete;

    InterfaceConfigResultOperation(InterfaceConfigResultOperation&&) noexcept = default;
    InterfaceConfigResultOperation& operator=(InterfaceConfigResultOperation&&) noexcept = default;

    InterfaceConfigResult Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const InterfaceConfigResult&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

// Custom operation for interfaceStatistics result
class InterfaceStatisticsResultOperation {
public:
    explicit InterfaceStatisticsResultOperation(FireboltOperation op);
    ~InterfaceStatisticsResultOperation();

    InterfaceStatisticsResultOperation(const InterfaceStatisticsResultOperation&) = delete;
    InterfaceStatisticsResultOperation& operator=(const InterfaceStatisticsResultOperation&) = delete;

    InterfaceStatisticsResultOperation(InterfaceStatisticsResultOperation&&) noexcept = default;
    InterfaceStatisticsResultOperation& operator=(InterfaceStatisticsResultOperation&&) noexcept = default;

    InterfaceStatisticsResult Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const InterfaceStatisticsResult&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

// Custom operation for interfaceDetails result
class InterfaceDetailsResultOperation {
public:
    explicit InterfaceDetailsResultOperation(FireboltOperation op);
    ~InterfaceDetailsResultOperation();

    InterfaceDetailsResultOperation(const InterfaceDetailsResultOperation&) = delete;
    InterfaceDetailsResultOperation& operator=(const InterfaceDetailsResultOperation&) = delete;

    InterfaceDetailsResultOperation(InterfaceDetailsResultOperation&&) noexcept = default;
    InterfaceDetailsResultOperation& operator=(InterfaceDetailsResultOperation&&) noexcept = default;

    InterfaceDetailsResult Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const InterfaceDetailsResult&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

// Typed subscription wrapper for interface status changed events
class InterfaceStatusChangedPayloadSubscription {
public:
    explicit InterfaceStatusChangedPayloadSubscription(FireboltSubscription subscription);
    ~InterfaceStatusChangedPayloadSubscription();

    InterfaceStatusChangedPayloadSubscription(const InterfaceStatusChangedPayloadSubscription&) = delete;
    InterfaceStatusChangedPayloadSubscription& operator=(const InterfaceStatusChangedPayloadSubscription&) = delete;

    InterfaceStatusChangedPayloadSubscription(InterfaceStatusChangedPayloadSubscription&&) noexcept = default;
    InterfaceStatusChangedPayloadSubscription& operator=(InterfaceStatusChangedPayloadSubscription&&) noexcept = default;

    bool IsValid() const;
    bool IsActive() const;
    bool Unsubscribe();
    void OnEvent(std::function<void(const InterfaceStatusChangedPayload&, bool)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

// Typed subscription wrapper for interface config changed events
class InterfaceConfigChangedPayloadSubscription {
public:
    explicit InterfaceConfigChangedPayloadSubscription(FireboltSubscription subscription);
    ~InterfaceConfigChangedPayloadSubscription();

    InterfaceConfigChangedPayloadSubscription(const InterfaceConfigChangedPayloadSubscription&) = delete;
    InterfaceConfigChangedPayloadSubscription& operator=(const InterfaceConfigChangedPayloadSubscription&) = delete;

    InterfaceConfigChangedPayloadSubscription(InterfaceConfigChangedPayloadSubscription&&) noexcept = default;
    InterfaceConfigChangedPayloadSubscription& operator=(InterfaceConfigChangedPayloadSubscription&&) noexcept = default;

    bool IsValid() const;
    bool IsActive() const;
    bool Unsubscribe();
    void OnEvent(std::function<void(const InterfaceConfigChangedPayload&, bool)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

// Typed subscription wrapper for interface details changed events
class InterfaceDetailsChangedPayloadSubscription {
public:
    explicit InterfaceDetailsChangedPayloadSubscription(FireboltSubscription subscription);
    ~InterfaceDetailsChangedPayloadSubscription();

    InterfaceDetailsChangedPayloadSubscription(const InterfaceDetailsChangedPayloadSubscription&) = delete;
    InterfaceDetailsChangedPayloadSubscription& operator=(const InterfaceDetailsChangedPayloadSubscription&) = delete;

    InterfaceDetailsChangedPayloadSubscription(InterfaceDetailsChangedPayloadSubscription&&) noexcept = default;
    InterfaceDetailsChangedPayloadSubscription& operator=(InterfaceDetailsChangedPayloadSubscription&&) noexcept = default;

    bool IsValid() const;
    bool IsActive() const;
    bool Unsubscribe();
    void OnEvent(std::function<void(const InterfaceDetailsChangedPayload&, bool)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

class INRDP {
public:
    virtual ~INRDP() = default;

    virtual StringOperation Esn() = 0;

    virtual InterfacesOperation Interfaces() = 0;

    virtual InterfaceConfigResultOperation Interfaceconfig(std::string interfaceName) = 0;

    virtual InterfaceStatisticsResultOperation Interfacestatistics(std::string interfaceName) = 0;

    virtual InterfaceDetailsResultOperation Interfacedetails(std::string interfaceName) = 0;

    virtual InterfaceStatusChangedPayloadSubscription OnInterfaceStatusChanged(std::function<void(const InterfaceStatusChangedPayload&, bool cancelled)> listener) = 0;

    virtual InterfaceConfigChangedPayloadSubscription OnInterfaceConfigChanged(std::function<void(const InterfaceConfigChangedPayload&, bool cancelled)> listener) = 0;

    virtual InterfaceDetailsChangedPayloadSubscription OnInterfaceDetailsChanged(std::function<void(const InterfaceDetailsChangedPayload&, bool cancelled)> listener) = 0;

};


class NRDP : public INRDP {
public:
    explicit NRDP(core::FireboltClient& client);

    ~NRDP();

    StringOperation Esn() override;

    InterfacesOperation Interfaces() override;

    InterfaceConfigResultOperation Interfaceconfig(std::string interfaceName) override;

    InterfaceStatisticsResultOperation Interfacestatistics(std::string interfaceName) override;

    InterfaceDetailsResultOperation Interfacedetails(std::string interfaceName) override;

    InterfaceStatusChangedPayloadSubscription OnInterfaceStatusChanged(std::function<void(const InterfaceStatusChangedPayload&, bool cancelled)> listener) override;

    InterfaceConfigChangedPayloadSubscription OnInterfaceConfigChanged(std::function<void(const InterfaceConfigChangedPayload&, bool cancelled)> listener) override;

    InterfaceDetailsChangedPayloadSubscription OnInterfaceDetailsChanged(std::function<void(const InterfaceDetailsChangedPayload&, bool cancelled)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


INRDP& GetNRDPHandle(core::FireboltClient& client);

} // namespace nrdp
} // namespace extension
} // namespace firebolt
