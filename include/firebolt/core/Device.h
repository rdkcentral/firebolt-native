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
#include <memory>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/StringOperation.h>
#include <firebolt/common/operations/UInt64Operation.h>
#include <firebolt/common/operations/DoubleOperation.h>
#include <firebolt/common/subscriptions/BoolSubscription.h>
#include <firebolt/common/subscriptions/StringSubscription.h>

namespace firebolt {
namespace core {
namespace device {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::BoolOperation;
using common::StringOperation;
using common::UInt64Operation;
using common::DoubleOperation;
using common::BoolSubscription;
using common::StringSubscription;

// Primitive type definition
using FireboltString = std::string;

enum class DeviceClass {
    Ott,  // No tuner/demod, no integrated display
    Stb,  // With tuner/demod, no integrated display
    Tv,  // Possibly tuner/demod, with integrated display
};

std::string DeviceClassToString(DeviceClass value);
DeviceClass DeviceClassFromString(const std::string& str);

struct HdrCapabilities {
    bool hdr10;
    bool hdr10Plus;
    bool dolbyVision;
    bool hlg;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};

// Custom operation for HdrCapabilities
class HdrCapabilitiesOperation {
public:
    explicit HdrCapabilitiesOperation(FireboltOperation op);
    ~HdrCapabilitiesOperation();

    HdrCapabilitiesOperation(const HdrCapabilitiesOperation&) = delete;
    HdrCapabilitiesOperation& operator=(const HdrCapabilitiesOperation&) = delete;

    HdrCapabilitiesOperation(HdrCapabilitiesOperation&&) noexcept = default;
    HdrCapabilitiesOperation& operator=(HdrCapabilitiesOperation&&) noexcept = default;

    HdrCapabilities Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const HdrCapabilities&)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

/**
 * @brief Wrapper for a FireboltSubscription that provides typed HdrCapabilities event callbacks
 *
 * Wraps FireboltSubscription to provide type-safe event callbacks for HdrCapabilities event data.
 * Internally parses JSON-RPC event payload and dispatches to typed callback.
 */
class HdrCapabilitiesSubscription {
public:
    explicit HdrCapabilitiesSubscription(FireboltSubscription subscription);
    ~HdrCapabilitiesSubscription();

    // Disable copy
    HdrCapabilitiesSubscription(const HdrCapabilitiesSubscription&) = delete;
    HdrCapabilitiesSubscription& operator=(const HdrCapabilitiesSubscription&) = delete;

    // Enable move
    HdrCapabilitiesSubscription(HdrCapabilitiesSubscription&&) noexcept = default;
    HdrCapabilitiesSubscription& operator=(HdrCapabilitiesSubscription&&) noexcept = default;

    bool IsValid() const;
    bool IsActive() const;
    bool Unsubscribe();
    void OnEvent(std::function<void(const HdrCapabilities&, bool)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


class IDevice {
public:
    virtual ~IDevice() = default;

    virtual HdrCapabilitiesOperation GetHdr() = 0;
    virtual BoolOperation GetDolbyatmosexperienceavailable() = 0;
    virtual StringOperation GetName() = 0;
    virtual StringOperation Uid() = 0;
    virtual StringOperation Deviceclass() = 0;
    virtual DoubleOperation Uptime() = 0;
    virtual StringOperation Brandname() = 0;
    virtual StringOperation Modelid() = 0;
    virtual StringOperation Osname() = 0;
    virtual StringOperation Osversion() = 0;
    virtual StringOperation Firmware() = 0;
    virtual UInt64Operation Timeinactivestate() = 0;
    virtual StringOperation Chipsetid() = 0;
    virtual StringOperation Manufacturer() = 0;
    virtual StringSubscription OnNameChanged(std::function<void(const std::string&, bool)> listener) = 0;
    virtual HdrCapabilitiesSubscription OnHdrChanged(std::function<void(const HdrCapabilities&, bool)> listener) = 0;
    virtual BoolSubscription OnDolbyAtmosExperienceAvailableChanged(std::function<void(bool, bool)> listener) = 0;
};


class Device : public IDevice {
public:
    explicit Device(core::FireboltClient& client);
    ~Device() = default;

    // Disable copy
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;

    // Enable move
    Device(Device&&) noexcept = default;
    Device& operator=(Device&&) noexcept = default;

    HdrCapabilitiesOperation GetHdr() override;
    BoolOperation GetDolbyatmosexperienceavailable() override;
    StringOperation GetName() override;
    StringOperation Uid() override;
    StringOperation Deviceclass() override;
    DoubleOperation Uptime() override;
    StringOperation Brandname() override;
    StringOperation Modelid() override;
    StringOperation Osname() override;
    StringOperation Osversion() override;
    StringOperation Firmware() override;
    UInt64Operation Timeinactivestate() override;
    StringOperation Chipsetid() override;
    StringOperation Manufacturer() override;
    StringSubscription OnNameChanged(std::function<void(const std::string&, bool)> listener) override;
    HdrCapabilitiesSubscription OnHdrChanged(std::function<void(const HdrCapabilities&, bool)> listener) override;
    BoolSubscription OnDolbyAtmosExperienceAvailableChanged(std::function<void(bool, bool)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


IDevice& GetDeviceHandle(core::FireboltClient& client);

} // namespace device
} // namespace core
} // namespace firebolt
