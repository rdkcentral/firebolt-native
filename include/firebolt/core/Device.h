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
namespace core {
namespace device {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class DeviceClass {
    Ott,  // No tuner/demod, no integrated display
    Stb,  // With tuner/demod, no integrated display
    Tv,  // Possibly tuner/demod, with integrated display
};

std::string DeviceClassToString(DeviceClass value);
DeviceClass DeviceClassFromString(const std::string& str);

struct HdrCapabilities : public FireboltModel<HdrCapabilities> {
    bool hdr10;
    bool hdr10Plus;
    bool dolbyVision;
    bool hlg;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};


class IDevice {
public:
    virtual ~IDevice() = default;

    virtual FireboltOperation<HdrCapabilities> GetHdr() = 0;

    virtual FireboltOperation<bool> GetDolbyatmosexperienceavailable() = 0;

    virtual FireboltOperation<std::string> GetName() = 0;

    virtual FireboltOperation<std::string> Uid() = 0;

    virtual FireboltOperation<std::string> Deviceclass() = 0;

    virtual FireboltOperation<double> Uptime() = 0;

    virtual FireboltOperation<std::string> Brandname() = 0;

    virtual FireboltOperation<std::string> Modelid() = 0;

    virtual FireboltOperation<std::string> Osname() = 0;

    virtual FireboltOperation<std::string> Osversion() = 0;

    virtual FireboltOperation<std::string> Firmware() = 0;

    virtual FireboltOperation<uint64_t> Timeinactivestate() = 0;

    virtual FireboltOperation<std::string> Chipsetid() = 0;

    virtual FireboltOperation<std::string> Manufacturer() = 0;

    virtual FireboltSubscription OnNameChanged(std::function<void(const std::string&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnHdrChanged(std::function<void(const HdrCapabilities&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnDolbyAtmosExperienceAvailableChanged(std::function<void(const bool&, bool cancelled)> listener) = 0;

};


class Device : public IDevice {
public:
    explicit Device(core::FireboltClient& client);

    FireboltOperation<HdrCapabilities> GetHdr() override;

    FireboltOperation<bool> GetDolbyatmosexperienceavailable() override;

    FireboltOperation<std::string> GetName() override;

    FireboltOperation<std::string> Uid() ;

    FireboltOperation<std::string> Deviceclass() ;

    FireboltOperation<double> Uptime() ;

    FireboltOperation<std::string> Brandname() ;

    FireboltOperation<std::string> Modelid() ;

    FireboltOperation<std::string> Osname() ;

    FireboltOperation<std::string> Osversion() ;

    FireboltOperation<std::string> Firmware() ;

    FireboltOperation<uint64_t> Timeinactivestate() ;

    FireboltOperation<std::string> Chipsetid() ;

    FireboltOperation<std::string> Manufacturer() ;

    FireboltSubscription OnNameChanged(std::function<void(const std::string&, bool cancelled)> listener) override;

    FireboltSubscription OnHdrChanged(std::function<void(const HdrCapabilities&, bool cancelled)> listener) override;

    FireboltSubscription OnDolbyAtmosExperienceAvailableChanged(std::function<void(const bool&, bool cancelled)> listener) override;

protected:
    core::FireboltClient& m_client;

private:
};


IDevice& GetDeviceHandle(core::FireboltClient& client);

} // namespace device
} // namespace core
} // namespace firebolt
