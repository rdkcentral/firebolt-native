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

std::string HdcpTypeToString(HdcpType value);
HdcpType HdcpTypeFromString(const std::string& str);

enum class CecState {
    Active,  // TV is on and device is active source
    Inactive,  // TV is off or device is not active source
    Unsupported,  // CEC is not enabled on TV
};

std::string CecStateToString(CecState value);
CecState CecStateFromString(const std::string& str);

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

std::string RefreshRateToString(RefreshRate value);
RefreshRate RefreshRateFromString(const std::string& str);

enum class ColorDepth {
    _0,  // No display connected (OTT/STB only)
    _8,  // 8-bit color
    _10,  // 10-bit color
    _12,  // 12-bit color
};

std::string ColorDepthToString(ColorDepth value);
ColorDepth ColorDepthFromString(const std::string& str);

enum class ColorFormat {
    Ycbcr420,  // YCbCr 4:2:0
    Ycbcr422,  // YCbCr 4:2:2
    Ycbcr444,  // YCbCr 4:4:4
    Rgb444,  // RGB 4:4:4
    None,  // No display connected (OTT/STB only)
};

std::string ColorFormatToString(ColorFormat value);
ColorFormat ColorFormatFromString(const std::string& str);

enum class Colorimetry {
    Bt2020rgb,  // BT.2020 RGB
    Bt2020ycc,  // BT.2020 YCC
    Bt709,  // BT.709
    Oprgb,  // opRGB
    None,  // No display connected (OTT/STB only)
};

std::string ColorimetryToString(Colorimetry value);
Colorimetry ColorimetryFromString(const std::string& str);

enum class DynamicRange {
    Hdr10,  // HDR10
    Hdr10plus,  // HDR10+
    DolbyVision,  // Dolby Vision
    Hlg,  // HLG
    Sdr,  // SDR
    None,  // No display connected (OTT/STB only)
};

std::string DynamicRangeToString(DynamicRange value);
DynamicRange DynamicRangeFromString(const std::string& str);

enum class QuantizationRange {
    Limited,  // Limited range (16-235)
    Full,  // Full range (0-255)
    None,  // No display connected (OTT/STB only)
};

std::string QuantizationRangeToString(QuantizationRange value);
QuantizationRange QuantizationRangeFromString(const std::string& str);

enum class FollowSourceFrameRate {
    Disabled,  // Fixed refresh rate
    Manual,  // App-controlled refresh rate
    Auto,  // Automatically follow source frame rate
};

std::string FollowSourceFrameRateToString(FollowSourceFrameRate value);
FollowSourceFrameRate FollowSourceFrameRateFromString(const std::string& str);

struct VideoResolution : public FireboltModel<VideoResolution> {
    uint64_t width;
    uint64_t height;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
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
    explicit VideoOutput(core::FireboltClient& client);

    FireboltOperation<VideoResolution> GetResolution() override;

    FireboltOperation<std::string> GetHdcp() override;

    FireboltOperation<std::string> GetCecstate() override;

    FireboltOperation<std::string> GetRefreshrate() override;

    FireboltOperation<std::string> GetColordepth() override;

    FireboltOperation<std::string> GetColorformat() override;

    FireboltOperation<std::string> GetColorimetry() override;

    FireboltOperation<std::string> GetDynamicrange() override;

    FireboltOperation<std::string> GetQuantizationrange() override;

    FireboltOperation<std::string> GetFollowsourceframerate() override;

    FireboltSubscription OnResolutionChanged(std::function<void(const VideoResolution&, bool cancelled)> listener) override;

    FireboltSubscription OnHdcpChanged(std::function<void(const HdcpType&, bool cancelled)> listener) override;

protected:
    core::FireboltClient& m_client;

private:
};


IVideoOutput& GetVideoOutputHandle(core::FireboltClient& client);

} // namespace videooutput
} // namespace core
} // namespace firebolt
