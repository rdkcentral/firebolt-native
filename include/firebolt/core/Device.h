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

inline static std::string DeviceClassToString(DeviceClass value) {
    switch (value) {
        case DeviceClass::Ott: return "ott";
        case DeviceClass::Stb: return "stb";
        case DeviceClass::Tv: return "tv";
    }
    return "ott";  // default
}

inline static DeviceClass DeviceClassFromString(const std::string& str) {
    if (str == "ott") return DeviceClass::Ott;
    if (str == "stb") return DeviceClass::Stb;
    if (str == "tv") return DeviceClass::Tv;
    return DeviceClass::Ott;  // default
}

struct HdrCapabilities : public FireboltModel<HdrCapabilities> {
    bool hdr10;
    bool hdr10Plus;
    bool dolbyVision;
    bool hlg;

    void write(FireboltObject& object) const {
        object.set<bool>("hdr10", hdr10);
        object.set<bool>("hdr10Plus", hdr10Plus);
        object.set<bool>("dolbyVision", dolbyVision);
        object.set<bool>("hlg", hlg);
    }

    void read(const FireboltObject& object) {
        if (object.has("hdr10")) {
            hdr10 = object.get<bool>("hdr10");
        }
        if (object.has("hdr10Plus")) {
            hdr10Plus = object.get<bool>("hdr10Plus");
        }
        if (object.has("dolbyVision")) {
            dolbyVision = object.get<bool>("dolbyVision");
        }
        if (object.has("hlg")) {
            hlg = object.get<bool>("hlg");
        }
    }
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
    explicit Device(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<HdrCapabilities> GetHdr() override
    {
        return m_client.Send<HdrCapabilities>("device.hdr", FireboltObject{});
    }

    FireboltOperation<bool> GetDolbyatmosexperienceavailable() override
    {
        return m_client.Send<bool>("device.dolbyAtmosExperienceAvailable", FireboltObject{});
    }

    FireboltOperation<std::string> GetName() override
    {
        return m_client.Send<std::string>("device.name", FireboltObject{});
    }

    FireboltOperation<std::string> Uid() override
    {
        return m_client.Send<std::string>("device.uid", FireboltObject{});
    }

    FireboltOperation<std::string> Deviceclass() override
    {
        return m_client.Send<std::string>("device.deviceClass", FireboltObject{});
    }

    FireboltOperation<double> Uptime() override
    {
        return m_client.Send<double>("device.uptime", FireboltObject{});
    }

    FireboltOperation<std::string> Brandname() override
    {
        return m_client.Send<std::string>("device.brandName", FireboltObject{});
    }

    FireboltOperation<std::string> Modelid() override
    {
        return m_client.Send<std::string>("device.modelId", FireboltObject{});
    }

    FireboltOperation<std::string> Osname() override
    {
        return m_client.Send<std::string>("device.osName", FireboltObject{});
    }

    FireboltOperation<std::string> Osversion() override
    {
        return m_client.Send<std::string>("device.osVersion", FireboltObject{});
    }

    FireboltOperation<std::string> Firmware() override
    {
        return m_client.Send<std::string>("device.firmware", FireboltObject{});
    }

    FireboltOperation<uint64_t> Timeinactivestate() override
    {
        return m_client.Send<uint64_t>("device.timeInActiveState", FireboltObject{});
    }

    FireboltOperation<std::string> Chipsetid() override
    {
        return m_client.Send<std::string>("device.chipsetId", FireboltObject{});
    }

    FireboltOperation<std::string> Manufacturer() override
    {
        return m_client.Send<std::string>("device.manufacturer", FireboltObject{});
    }

    FireboltSubscription OnNameChanged(std::function<void(const std::string&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<std::string>("device.onNameChanged", [listener](const std::string& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnHdrChanged(std::function<void(const HdrCapabilities&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<HdrCapabilities>("device.onHdrChanged", [listener](const HdrCapabilities& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnDolbyAtmosExperienceAvailableChanged(std::function<void(const bool&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<bool>("device.onDolbyAtmosExperienceAvailableChanged", [listener](const bool& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

private:
    core::FireboltClient& m_client;
};

inline IDevice& DeviceInterface(core::FireboltClient& client)
{
    return client.GetInterface<Device>();
}

} // namespace device
} // namespace core
} // namespace firebolt
