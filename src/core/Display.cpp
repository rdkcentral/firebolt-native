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

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace core {
namespace display {

using common::FireboltObject;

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
    object.set<uint64_t>("width", width);
    object.set<uint64_t>("height", height);
}

void PhysicalSize::read(const FireboltObject& object) {
    if (object.has("width")) {
        width = object.get<uint64_t>("width");
    }
    if (object.has("height")) {
        height = object.get<uint64_t>("height");
    }
}

void Resolution::write(FireboltObject& object) const {
    object.set<uint64_t>("width", width);
    object.set<uint64_t>("height", height);
}

void Resolution::read(const FireboltObject& object) {
    if (object.has("width")) {
        width = object.get<uint64_t>("width");
    }
    if (object.has("height")) {
        height = object.get<uint64_t>("height");
    }
}




firebolt::core::display::Display::Display(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<PhysicalSize> firebolt::core::display::Display::Size()
{
    return m_client.Send<PhysicalSize>("display.size", FireboltObject{});
}

FireboltOperation<Resolution> firebolt::core::display::Display::Maxresolution()
{
    return m_client.Send<Resolution>("display.maxResolution", FireboltObject{});
}

FireboltOperation<std::string> firebolt::core::display::Display::Edid()
{
    return m_client.Send<std::string>("display.edid", FireboltObject{});
}

FireboltOperation<bool> firebolt::core::display::Display::Connected()
{
    return m_client.Send<bool>("display.connected", FireboltObject{});
}

IDisplay& GetDisplayHandle(core::FireboltClient& client)
{
    return static_cast<IDisplay&>(client.GetInterface<Display>());
}


} // namespace display
} // namespace core
} // namespace firebolt
