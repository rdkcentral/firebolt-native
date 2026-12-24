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

#include "firebolt/core/Display.h"

#include <chrono>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/detail/Payload.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/StringOperation.h>

namespace firebolt {
namespace core {
namespace display {

using common::FireboltObject;
using common::FireboltOperation;
using common::BoolOperation;
using common::StringOperation;

std::string ColorimetryValueToString(ColorimetryValue value) {
    switch (value) {
        case ColorimetryValue::Bt709: return "bt709";
        case ColorimetryValue::Bt2020: return "bt2020";
    }
    return "bt709";  // default
}

ColorimetryValue ColorimetryValueFromString(const std::string& str) {
    if (str == "bt709") return ColorimetryValue::Bt709;
    if (str == "bt2020") return ColorimetryValue::Bt2020;
    return ColorimetryValue::Bt709;  // default
}

std::string VideoResolutionToString(VideoResolution value) {
    switch (value) {
        case VideoResolution::_720p50: return "720p50";
        case VideoResolution::_720p60: return "720p60";
        case VideoResolution::_1080p50: return "1080p50";
        case VideoResolution::_1080p60: return "1080p60";
        case VideoResolution::_2160p50: return "2160p50";
        case VideoResolution::_2160p60: return "2160p60";
    }
    return "720p50";  // default
}

VideoResolution VideoResolutionFromString(const std::string& str) {
    if (str == "720p50") return VideoResolution::_720p50;
    if (str == "720p60") return VideoResolution::_720p60;
    if (str == "1080p50") return VideoResolution::_1080p50;
    if (str == "1080p60") return VideoResolution::_1080p60;
    if (str == "2160p50") return VideoResolution::_2160p50;
    if (str == "2160p60") return VideoResolution::_2160p60;
    return VideoResolution::_720p50;  // default
}

void PhysicalSize::write(FireboltObject& object) const {
    object.set("width", width);
    object.set("height", height);
}

void PhysicalSize::read(const FireboltObject& object) {
    if (object.has("width")) {
        width = object.getUint64("width");
    }
    if (object.has("height")) {
        height = object.getUint64("height");
    }
}

void Resolution::write(FireboltObject& object) const {
    object.set("width", width);
    object.set("height", height);
}

void Resolution::read(const FireboltObject& object) {
    if (object.has("width")) {
        width = object.getUint64("width");
    }
    if (object.has("height")) {
        height = object.getUint64("height");
    }
}

// PhysicalSizeOperation implementation
struct PhysicalSizeOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    PhysicalSize parseSize(const std::string& json) const {
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        PhysicalSize size{};
        size.read(obj);
        return size;
    }
};

PhysicalSizeOperation::PhysicalSizeOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {}

PhysicalSizeOperation::~PhysicalSizeOperation() = default;

PhysicalSize PhysicalSizeOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseSize(json);
}

void PhysicalSizeOperation::Then(std::function<void(const PhysicalSize&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseSize(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void PhysicalSizeOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

// MaxResolutionOperation implementation
struct MaxResolutionOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    Resolution parseResolution(const std::string& json) const {
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        Resolution resolution{};
        resolution.read(obj);
        return resolution;
    }
};

MaxResolutionOperation::MaxResolutionOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {}

MaxResolutionOperation::~MaxResolutionOperation() = default;

Resolution MaxResolutionOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseResolution(json);
}

void MaxResolutionOperation::Then(std::function<void(const Resolution&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseResolution(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void MaxResolutionOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

struct Display::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::display::Display::Display(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::display::Display::~Display() = default;

PhysicalSizeOperation firebolt::core::display::Display::Size()
{
    return PhysicalSizeOperation(m_impl->client->Send("display.size", "{}"));
}

MaxResolutionOperation firebolt::core::display::Display::Maxresolution()
{
    return MaxResolutionOperation(m_impl->client->Send("display.maxResolution", "{}"));
}

StringOperation firebolt::core::display::Display::Edid()
{
    return StringOperation(m_impl->client->Send("display.edid", "{}"));
}

BoolOperation firebolt::core::display::Display::Connected()
{
    return BoolOperation(m_impl->client->Send("display.connected", "{}"));
}

IDisplay& GetDisplayHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(IDisplay), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<Display>(std::make_shared<Display>(client));
    });
    return *static_cast<IDisplay*>(instance.get());
}


} // namespace display
} // namespace core
} // namespace firebolt
