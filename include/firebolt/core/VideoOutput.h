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
namespace videooutput {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class HdcpType {
    Hdcp1_4,  // HDCP 1.4 negotiated
    Hdcp2_2,  // HDCP 2.2 negotiated
    None,  // No encrypted connection established
    Direct,  // Direct connection (TV device)
};

enum class CecState {
    Active,  // TV is on and device is active source
    Inactive,  // TV is off or device is not active source
    Unsupported,  // CEC is not enabled on TV
};

enum class RefreshRate {
    _0,  // No signal (OTT/STB with no TV)
    _23_976,  // 23.976 Hz (film)
    _24,  // 24 Hz (film)
    _25,  // 25 Hz (PAL)
    _29_97,  // 29.97 Hz (NTSC)
    _30,  // 30 Hz
    _50,  // 50 Hz (PAL)
    _59_94,  // 59.94 Hz (NTSC)
    _60,  // 60 Hz
};

enum class ColorDepth {
    _0,  // No display connected (OTT/STB only)
    _8,  // 8-bit color
    _10,  // 10-bit color
    _12,  // 12-bit color
};

enum class ColorFormat {
    Ycbcr420,  // YCbCr 4:2:0
    Ycbcr422,  // YCbCr 4:2:2
    Ycbcr444,  // YCbCr 4:4:4
    Rgb444,  // RGB 4:4:4
    None,  // No display connected (OTT/STB only)
};

enum class Colorimetry {
    Bt2020rgb,  // BT.2020 RGB
    Bt2020ycc,  // BT.2020 YCC
    Bt709,  // BT.709
    Oprgb,  // opRGB
    None,  // No display connected (OTT/STB only)
};

enum class DynamicRange {
    Hdr10,  // HDR10
    Hdr10plus,  // HDR10+
    DolbyVision,  // Dolby Vision
    Hlg,  // HLG
    Sdr,  // SDR
    None,  // No display connected (OTT/STB only)
};

enum class QuantizationRange {
    Limited,  // Limited range (16-235)
    Full,  // Full range (0-255)
    None,  // No display connected (OTT/STB only)
};

enum class FollowSourceFrameRate {
    Disabled,  // Fixed refresh rate
    Manual,  // App-controlled refresh rate
    Auto,  // Automatically follow source frame rate
};

inline static std::string HdcpTypeToString(HdcpType value) {
    switch (value) {
        case HdcpType::Hdcp1_4: return "hdcp1.4";
        case HdcpType::Hdcp2_2: return "hdcp2.2";
        case HdcpType::None: return "none";
        case HdcpType::Direct: return "direct";
    }
    return "hdcp1.4";  // default
}

inline static HdcpType HdcpTypeFromString(const std::string& str) {
    if (str == "hdcp1.4") return HdcpType::Hdcp1_4;
    if (str == "hdcp2.2") return HdcpType::Hdcp2_2;
    if (str == "none") return HdcpType::None;
    if (str == "direct") return HdcpType::Direct;
    return HdcpType::Hdcp1_4;  // default
}

inline static std::string CecStateToString(CecState value) {
    switch (value) {
        case CecState::Active: return "active";
        case CecState::Inactive: return "inactive";
        case CecState::Unsupported: return "unsupported";
    }
    return "active";  // default
}

inline static CecState CecStateFromString(const std::string& str) {
    if (str == "active") return CecState::Active;
    if (str == "inactive") return CecState::Inactive;
    if (str == "unsupported") return CecState::Unsupported;
    return CecState::Active;  // default
}

inline static std::string RefreshRateToString(RefreshRate value) {
    switch (value) {
        case RefreshRate::_0: return "0";
        case RefreshRate::_23_976: return "23.976";
        case RefreshRate::_24: return "24";
        case RefreshRate::_25: return "25";
        case RefreshRate::_29_97: return "29.97";
        case RefreshRate::_30: return "30";
        case RefreshRate::_50: return "50";
        case RefreshRate::_59_94: return "59.94";
        case RefreshRate::_60: return "60";
    }
    return "0";  // default
}

inline static RefreshRate RefreshRateFromString(const std::string& str) {
    if (str == "0") return RefreshRate::_0;
    if (str == "23.976") return RefreshRate::_23_976;
    if (str == "24") return RefreshRate::_24;
    if (str == "25") return RefreshRate::_25;
    if (str == "29.97") return RefreshRate::_29_97;
    if (str == "30") return RefreshRate::_30;
    if (str == "50") return RefreshRate::_50;
    if (str == "59.94") return RefreshRate::_59_94;
    if (str == "60") return RefreshRate::_60;
    return RefreshRate::_0;  // default
}

inline static std::string ColorDepthToString(ColorDepth value) {
    switch (value) {
        case ColorDepth::_0: return "0";
        case ColorDepth::_8: return "8";
        case ColorDepth::_10: return "10";
        case ColorDepth::_12: return "12";
    }
    return "0";  // default
}

inline static ColorDepth ColorDepthFromString(const std::string& str) {
    if (str == "0") return ColorDepth::_0;
    if (str == "8") return ColorDepth::_8;
    if (str == "10") return ColorDepth::_10;
    if (str == "12") return ColorDepth::_12;
    return ColorDepth::_0;  // default
}

inline static std::string ColorFormatToString(ColorFormat value) {
    switch (value) {
        case ColorFormat::Ycbcr420: return "ycbcr420";
        case ColorFormat::Ycbcr422: return "ycbcr422";
        case ColorFormat::Ycbcr444: return "ycbcr444";
        case ColorFormat::Rgb444: return "rgb444";
        case ColorFormat::None: return "none";
    }
    return "ycbcr420";  // default
}

inline static ColorFormat ColorFormatFromString(const std::string& str) {
    if (str == "ycbcr420") return ColorFormat::Ycbcr420;
    if (str == "ycbcr422") return ColorFormat::Ycbcr422;
    if (str == "ycbcr444") return ColorFormat::Ycbcr444;
    if (str == "rgb444") return ColorFormat::Rgb444;
    if (str == "none") return ColorFormat::None;
    return ColorFormat::Ycbcr420;  // default
}

inline static std::string ColorimetryToString(Colorimetry value) {
    switch (value) {
        case Colorimetry::Bt2020rgb: return "bt2020rgb";
        case Colorimetry::Bt2020ycc: return "bt2020ycc";
        case Colorimetry::Bt709: return "bt709";
        case Colorimetry::Oprgb: return "oprgb";
        case Colorimetry::None: return "none";
    }
    return "bt2020rgb";  // default
}

inline static Colorimetry ColorimetryFromString(const std::string& str) {
    if (str == "bt2020rgb") return Colorimetry::Bt2020rgb;
    if (str == "bt2020ycc") return Colorimetry::Bt2020ycc;
    if (str == "bt709") return Colorimetry::Bt709;
    if (str == "oprgb") return Colorimetry::Oprgb;
    if (str == "none") return Colorimetry::None;
    return Colorimetry::Bt2020rgb;  // default
}

inline static std::string DynamicRangeToString(DynamicRange value) {
    switch (value) {
        case DynamicRange::Hdr10: return "hdr10";
        case DynamicRange::Hdr10plus: return "hdr10plus";
        case DynamicRange::DolbyVision: return "dolbyVision";
        case DynamicRange::Hlg: return "hlg";
        case DynamicRange::Sdr: return "sdr";
        case DynamicRange::None: return "none";
    }
    return "hdr10";  // default
}

inline static DynamicRange DynamicRangeFromString(const std::string& str) {
    if (str == "hdr10") return DynamicRange::Hdr10;
    if (str == "hdr10plus") return DynamicRange::Hdr10plus;
    if (str == "dolbyVision") return DynamicRange::DolbyVision;
    if (str == "hlg") return DynamicRange::Hlg;
    if (str == "sdr") return DynamicRange::Sdr;
    if (str == "none") return DynamicRange::None;
    return DynamicRange::Hdr10;  // default
}

inline static std::string QuantizationRangeToString(QuantizationRange value) {
    switch (value) {
        case QuantizationRange::Limited: return "limited";
        case QuantizationRange::Full: return "full";
        case QuantizationRange::None: return "none";
    }
    return "limited";  // default
}

inline static QuantizationRange QuantizationRangeFromString(const std::string& str) {
    if (str == "limited") return QuantizationRange::Limited;
    if (str == "full") return QuantizationRange::Full;
    if (str == "none") return QuantizationRange::None;
    return QuantizationRange::Limited;  // default
}

inline static std::string FollowSourceFrameRateToString(FollowSourceFrameRate value) {
    switch (value) {
        case FollowSourceFrameRate::Disabled: return "disabled";
        case FollowSourceFrameRate::Manual: return "manual";
        case FollowSourceFrameRate::Auto: return "auto";
    }
    return "disabled";  // default
}

inline static FollowSourceFrameRate FollowSourceFrameRateFromString(const std::string& str) {
    if (str == "disabled") return FollowSourceFrameRate::Disabled;
    if (str == "manual") return FollowSourceFrameRate::Manual;
    if (str == "auto") return FollowSourceFrameRate::Auto;
    return FollowSourceFrameRate::Disabled;  // default
}

struct VideoResolution : public FireboltModel<VideoResolution> {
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


class IVideoOutput {
public:
    virtual ~IVideoOutput() = default;

    virtual FireboltOperation<VideoResolution> GetResolution() = 0;

    virtual FireboltOperation<std::string> GetHdcp() = 0;

    virtual FireboltOperation<std::string> GetCecstate() = 0;

    virtual FireboltOperation<std::string> GetRefreshrate() = 0;

    virtual FireboltOperation<std::string> GetColordepth() = 0;

    virtual FireboltOperation<std::string> GetColorformat() = 0;

    virtual FireboltOperation<std::string> GetColorimetry() = 0;

    virtual FireboltOperation<std::string> GetDynamicrange() = 0;

    virtual FireboltOperation<std::string> GetQuantizationrange() = 0;

    virtual FireboltOperation<std::string> GetFollowsourceframerate() = 0;

    virtual FireboltSubscription OnResolutionChanged(std::function<void(const VideoResolution&, bool cancelled)> listener) = 0;

    virtual FireboltSubscription OnHdcpChanged(std::function<void(const HdcpType&, bool cancelled)> listener) = 0;

};

class VideoOutput : public IVideoOutput {
public:
    explicit VideoOutput(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<VideoResolution> GetResolution() override
    {
        return m_client.Send<VideoResolution>("videooutput.resolution", FireboltObject{});
    }

    FireboltOperation<std::string> GetHdcp() override
    {
        return m_client.Send<std::string>("videooutput.hdcp", FireboltObject{});
    }

    FireboltOperation<std::string> GetCecstate() override
    {
        return m_client.Send<std::string>("videooutput.cecState", FireboltObject{});
    }

    FireboltOperation<std::string> GetRefreshrate() override
    {
        return m_client.Send<std::string>("videooutput.refreshRate", FireboltObject{});
    }

    FireboltOperation<std::string> GetColordepth() override
    {
        return m_client.Send<std::string>("videooutput.colorDepth", FireboltObject{});
    }

    FireboltOperation<std::string> GetColorformat() override
    {
        return m_client.Send<std::string>("videooutput.colorFormat", FireboltObject{});
    }

    FireboltOperation<std::string> GetColorimetry() override
    {
        return m_client.Send<std::string>("videooutput.colorimetry", FireboltObject{});
    }

    FireboltOperation<std::string> GetDynamicrange() override
    {
        return m_client.Send<std::string>("videooutput.dynamicRange", FireboltObject{});
    }

    FireboltOperation<std::string> GetQuantizationrange() override
    {
        return m_client.Send<std::string>("videooutput.quantizationRange", FireboltObject{});
    }

    FireboltOperation<std::string> GetFollowsourceframerate() override
    {
        return m_client.Send<std::string>("videooutput.followSourceFrameRate", FireboltObject{});
    }

    FireboltSubscription OnResolutionChanged(std::function<void(const VideoResolution&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<VideoResolution>("videooutput.onResolutionChanged", [listener](const VideoResolution& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

    FireboltSubscription OnHdcpChanged(std::function<void(const HdcpType&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<std::string>("videooutput.onHdcpChanged", [listener](const std::string& value, bool cancelled) {
            listener(HdcpTypeFromString(value), cancelled);
        });
    }

private:
    core::FireboltClient& m_client;
};

inline IVideoOutput& VideoOutputInterface(core::FireboltClient& client)
{
    return client.GetInterface<VideoOutput>();
}

} // namespace videooutput
} // namespace core
} // namespace firebolt
