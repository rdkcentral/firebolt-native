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

std::string ColorimetryValueToString(ColorimetryValue value);
ColorimetryValue ColorimetryValueFromString(const std::string& str);

enum class VideoResolution {
    _720p50,  // 720p at 50Hz
    _720p60,  // 720p at 60Hz
    _1080p50,  // 1080p at 50Hz
    _1080p60,  // 1080p at 60Hz
    _2160p50,  // 2160p at 50Hz
    _2160p60,  // 2160p at 60Hz
};

std::string VideoResolutionToString(VideoResolution value);
VideoResolution VideoResolutionFromString(const std::string& str);

struct PhysicalSize : public FireboltModel<PhysicalSize> {
    uint64_t width;
    uint64_t height;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct Resolution : public FireboltModel<Resolution> {
    uint64_t width;
    uint64_t height;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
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
    explicit Display(core::FireboltClient& client);

    FireboltOperation<PhysicalSize> Size() ;

    FireboltOperation<Resolution> Maxresolution() ;

    FireboltOperation<std::string> Edid() ;

    FireboltOperation<bool> Connected() ;

protected:
    core::FireboltClient& m_client;

private:
};


IDisplay& GetDisplayHandle(core::FireboltClient& client);

} // namespace display
} // namespace core
} // namespace firebolt
