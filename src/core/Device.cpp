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
#include <firebolt/common/detail/Payload.h>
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
using common::BoolOperation;
using common::StringOperation;
using common::UInt64Operation;
using common::DoubleOperation;
using common::BoolSubscription;
using common::StringSubscription;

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
    object.set("hdr10", hdr10);
    object.set("hdr10Plus", hdr10Plus);
    object.set("dolbyVision", dolbyVision);
    object.set("hlg", hlg);
}

void HdrCapabilities::read(const FireboltObject& object) {
    if (object.has("hdr10")) {
        hdr10 = object.getBool("hdr10");
    }
    if (object.has("hdr10Plus")) {
        hdr10Plus = object.getBool("hdr10Plus");
    }
    if (object.has("dolbyVision")) {
        dolbyVision = object.getBool("dolbyVision");
    }
    if (object.has("hlg")) {
        hlg = object.getBool("hlg");
    }
}

// HdrCapabilitiesOperation implementation
struct HdrCapabilitiesOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    HdrCapabilities parseHdrCapabilities(const std::string& json) const {
        HdrCapabilities result{};
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        result.read(obj);
        return result;
    }
};

HdrCapabilitiesOperation::HdrCapabilitiesOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

HdrCapabilitiesOperation::~HdrCapabilitiesOperation() = default;

HdrCapabilities HdrCapabilitiesOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseHdrCapabilities(json);
}

void HdrCapabilitiesOperation::Then(std::function<void(const HdrCapabilities&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseHdrCapabilities(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

struct HdrCapabilitiesSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}

    static HdrCapabilities parseHdrCapabilities(const std::string& json) {
        HdrCapabilities result{};
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        result.read(obj);
        return result;
    }
};

HdrCapabilitiesSubscription::HdrCapabilitiesSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

HdrCapabilitiesSubscription::~HdrCapabilitiesSubscription() = default;

HdrCapabilitiesSubscription::HdrCapabilitiesSubscription(HdrCapabilitiesSubscription&&) noexcept = default;
HdrCapabilitiesSubscription& HdrCapabilitiesSubscription::operator=(HdrCapabilitiesSubscription&&) noexcept = default;

bool HdrCapabilitiesSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool HdrCapabilitiesSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool HdrCapabilitiesSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void HdrCapabilitiesSubscription::OnEvent(std::function<void(const HdrCapabilities&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(HdrCapabilities{}, true);
            return;
        }
        callback(Impl::parseHdrCapabilities(message), false);
    });
}

struct Device::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::device::Device::Device(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client)) {
}

firebolt::core::device::Device::~Device() = default;

Device::Device(Device&&) noexcept = default;
Device& Device::operator=(Device&&) noexcept = default;

HdrCapabilitiesOperation firebolt::core::device::Device::GetHdr() {
    return HdrCapabilitiesOperation(m_impl->client->Send("device.hdr", "{}"));
}

BoolOperation firebolt::core::device::Device::GetDolbyatmosexperienceavailable() {
    return BoolOperation(m_impl->client->Send("device.dolbyAtmosExperienceAvailable", "{}"));
}

StringOperation firebolt::core::device::Device::GetName() {
    return StringOperation(m_impl->client->Send("device.name", "{}"));
}

StringOperation firebolt::core::device::Device::Uid() {
    return StringOperation(m_impl->client->Send("device.uid", "{}"));
}

StringOperation firebolt::core::device::Device::Deviceclass() {
    return StringOperation(m_impl->client->Send("device.deviceClass", "{}"));
}

DoubleOperation firebolt::core::device::Device::Uptime() {
    return DoubleOperation(m_impl->client->Send("device.uptime", "{}"));
}

StringOperation firebolt::core::device::Device::Brandname() {
    return StringOperation(m_impl->client->Send("device.brandName", "{}"));
}

StringOperation firebolt::core::device::Device::Modelid() {
    return StringOperation(m_impl->client->Send("device.modelId", "{}"));
}

StringOperation firebolt::core::device::Device::Osname() {
    return StringOperation(m_impl->client->Send("device.osName", "{}"));
}

StringOperation firebolt::core::device::Device::Osversion() {
    return StringOperation(m_impl->client->Send("device.osVersion", "{}"));
}

StringOperation firebolt::core::device::Device::Firmware() {
    return StringOperation(m_impl->client->Send("device.firmware", "{}"));
}

UInt64Operation firebolt::core::device::Device::Timeinactivestate() {
    return UInt64Operation(m_impl->client->Send("device.timeInActiveState", "{}"));
}

StringOperation firebolt::core::device::Device::Chipsetid() {
    return StringOperation(m_impl->client->Send("device.chipsetId", "{}"));
}

StringOperation firebolt::core::device::Device::Manufacturer() {
    return StringOperation(m_impl->client->Send("device.manufacturer", "{}"));
}

StringSubscription firebolt::core::device::Device::OnNameChanged(std::function<void(const std::string&, bool)> listener) {
    return StringSubscription(m_impl->client->Subscribe("device.onNameChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener("", true);
            return;
        }
        listener(common::detail::ExtractStringPayload(message), false);
    }));
}

HdrCapabilitiesSubscription firebolt::core::device::Device::OnHdrChanged(std::function<void(const HdrCapabilities&, bool)> listener) {
    return HdrCapabilitiesSubscription(m_impl->client->Subscribe("device.onHdrChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(HdrCapabilities{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        HdrCapabilities result{};
        result.read(obj);
        listener(result, false);
    }));
}

BoolSubscription firebolt::core::device::Device::OnDolbyAtmosExperienceAvailableChanged(std::function<void(bool, bool)> listener) {
    return BoolSubscription(m_impl->client->Subscribe("device.onDolbyAtmosExperienceAvailableChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(false, true);
            return;
        }
        listener(common::detail::ExtractBoolPayload(message), false);
    }));
}

IDevice& GetDeviceHandle(core::FireboltClient& client) {
    auto instance = client.GetInterface(typeid(IDevice), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<Device>(std::make_shared<Device>(client));
    });
    return *static_cast<IDevice*>(instance.get());
}

} // namespace device
} // namespace core
} // namespace firebolt
