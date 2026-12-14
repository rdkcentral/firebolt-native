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

#include "firebolt/core/Device.h"

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace core {
namespace device {

using common::FireboltObject;

std::string DeviceClassToString(DeviceClass value) {
    switch (value) {
        case DeviceClass::Ott: return "ott";
        case DeviceClass::Stb: return "stb";
        case DeviceClass::Tv: return "tv";
    }
    return "ott";  // default
}

DeviceClass DeviceClassFromString(const std::string& str) {
    if (str == "ott") return DeviceClass::Ott;
    if (str == "stb") return DeviceClass::Stb;
    if (str == "tv") return DeviceClass::Tv;
    return DeviceClass::Ott;  // default
}

void HdrCapabilities::write(FireboltObject& object) const {
    object.set<bool>("hdr10", hdr10);
    object.set<bool>("hdr10Plus", hdr10Plus);
    object.set<bool>("dolbyVision", dolbyVision);
    object.set<bool>("hlg", hlg);
}

void HdrCapabilities::read(const FireboltObject& object) {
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




firebolt::core::device::Device::Device(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<HdrCapabilities> firebolt::core::device::Device::GetHdr()
{
    return m_client.Send<HdrCapabilities>("device.hdr", FireboltObject{});
}

FireboltOperation<bool> firebolt::core::device::Device::GetDolbyatmosexperienceavailable()
{
    return m_client.Send<bool>("device.dolbyAtmosExperienceAvailable", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::device::Device::GetName()
{
    return m_client.Send<std::string>("device.name", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::device::Device::Uid()
{
    return m_client.Send<std::string>("device.uid", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::device::Device::Deviceclass()
{
    return m_client.Send<std::string>("device.deviceClass", FireboltObject{});
}

FireboltOperation<double> firebolt::core::device::Device::Uptime()
{
    return m_client.Send<double>("device.uptime", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::device::Device::Brandname()
{
    return m_client.Send<std::string>("device.brandName", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::device::Device::Modelid()
{
    return m_client.Send<std::string>("device.modelId", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::device::Device::Osname()
{
    return m_client.Send<std::string>("device.osName", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::device::Device::Osversion()
{
    return m_client.Send<std::string>("device.osVersion", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::device::Device::Firmware()
{
    return m_client.Send<std::string>("device.firmware", FireboltObject{});
}

FireboltOperation<uint64_t> firebolt::core::device::Device::Timeinactivestate()
{
    return m_client.Send<uint64_t>("device.timeInActiveState", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::device::Device::Chipsetid()
{
    return m_client.Send<std::string>("device.chipsetId", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::device::Device::Manufacturer()
{
    return m_client.Send<std::string>("device.manufacturer", FireboltObject{});
}

FireboltSubscription firebolt::core::device::Device::OnNameChanged(std::function<void(const std::string&, bool cancelled)> listener)
{
    return m_client.Subscribe<std::string>("device.onNameChanged", [listener](const std::string& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::device::Device::OnHdrChanged(std::function<void(const HdrCapabilities&, bool cancelled)> listener)
{
    return m_client.Subscribe<HdrCapabilities>("device.onHdrChanged", [listener](const HdrCapabilities& value, bool cancelled) {
        listener(value, cancelled);
    });
}

FireboltSubscription firebolt::core::device::Device::OnDolbyAtmosExperienceAvailableChanged(std::function<void(const bool&, bool cancelled)> listener)
{
    return m_client.Subscribe<bool>("device.onDolbyAtmosExperienceAvailableChanged", [listener](const bool& value, bool cancelled) {
        listener(value, cancelled);
    });
}

IDevice& GetDeviceHandle(core::FireboltClient& client)
{
    return static_cast<IDevice&>(client.GetInterface<Device>());
}


} // namespace device
} // namespace core
} // namespace firebolt
