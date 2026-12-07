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
namespace display {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class ColorimetryValue {
    Bt709,  // BT.709 colorimetry
    Bt2020,  // BT.2020 colorimetry
};

enum class VideoResolution {
    _720p50,  // 720p at 50Hz
    _720p60,  // 720p at 60Hz
    _1080p50,  // 1080p at 50Hz
    _1080p60,  // 1080p at 60Hz
    _2160p50,  // 2160p at 50Hz
    _2160p60,  // 2160p at 60Hz
};

inline static std::string ColorimetryValueToString(ColorimetryValue value) {
    switch (value) {
        case ColorimetryValue::Bt709: return "bt709";
        case ColorimetryValue::Bt2020: return "bt2020";
    }
    return "bt709";  // default
}

inline static ColorimetryValue ColorimetryValueFromString(const std::string& str) {
    if (str == "bt709") return ColorimetryValue::Bt709;
    if (str == "bt2020") return ColorimetryValue::Bt2020;
    return ColorimetryValue::Bt709;  // default
}

inline static std::string VideoResolutionToString(VideoResolution value) {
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

inline static VideoResolution VideoResolutionFromString(const std::string& str) {
    if (str == "720p50") return VideoResolution::_720p50;
    if (str == "720p60") return VideoResolution::_720p60;
    if (str == "1080p50") return VideoResolution::_1080p50;
    if (str == "1080p60") return VideoResolution::_1080p60;
    if (str == "2160p50") return VideoResolution::_2160p50;
    if (str == "2160p60") return VideoResolution::_2160p60;
    return VideoResolution::_720p50;  // default
}

struct PhysicalSize : public FireboltModel<PhysicalSize> {
    uint64_t width;
    uint64_t height;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("width", width);
        object.set<uint64_t>("height", height);
    }

    void read(const FireboltObject& object) {
        if (object.has("width")) {
            width = object.get<uint64_t>("width");
        }
        if (object.has("height")) {
            height = object.get<uint64_t>("height");
        }
    }
};

struct Resolution : public FireboltModel<Resolution> {
    uint64_t width;
    uint64_t height;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("width", width);
        object.set<uint64_t>("height", height);
    }

    void read(const FireboltObject& object) {
        if (object.has("width")) {
            width = object.get<uint64_t>("width");
        }
        if (object.has("height")) {
            height = object.get<uint64_t>("height");
        }
    }
};


class IDisplay {
public:
    virtual ~IDisplay() = default;

    virtual FireboltOperation<PhysicalSize> Size() = 0;

    virtual FireboltOperation<Resolution> Maxresolution() = 0;

    virtual FireboltOperation<std::string> Edid() = 0;

    virtual FireboltOperation<bool> Connected() = 0;

};

class Display : public IDisplay {
public:
    explicit Display(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<PhysicalSize> Size() override
    {
        return m_client.Send<PhysicalSize>("display.size", FireboltObject{});
    }

    FireboltOperation<Resolution> Maxresolution() override
    {
        return m_client.Send<Resolution>("display.maxResolution", FireboltObject{});
    }

    FireboltOperation<std::string> Edid() override
    {
        return m_client.Send<std::string>("display.edid", FireboltObject{});
    }

    FireboltOperation<bool> Connected() override
    {
        return m_client.Send<bool>("display.connected", FireboltObject{});
    }

private:
    core::FireboltClient& m_client;
};

inline IDisplay& DisplayInterface(core::FireboltClient& client)
{
    return client.GetInterface<Display>();
}

} // namespace display
} // namespace core
} // namespace firebolt
