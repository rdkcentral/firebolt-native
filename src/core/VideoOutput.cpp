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

#include "firebolt/core/VideoOutput.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/detail/Payload.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/StringOperation.h>

namespace firebolt {
namespace core {
namespace videooutput {

using common::FireboltObject;
using common::FireboltOperation;
using common::StringOperation;

std::string HdcpTypeToString(HdcpType value) {
    switch (value) {
        case HdcpType::Hdcp1_4: return "hdcp1.4";
        case HdcpType::Hdcp2_2: return "hdcp2.2";
        case HdcpType::None: return "none";
        case HdcpType::Direct: return "direct";
    }
    return "hdcp1.4";  // default
}

HdcpType HdcpTypeFromString(const std::string& str) {
    if (str == "hdcp1.4") return HdcpType::Hdcp1_4;
    if (str == "hdcp2.2") return HdcpType::Hdcp2_2;
    if (str == "none") return HdcpType::None;
    if (str == "direct") return HdcpType::Direct;
    return HdcpType::Hdcp1_4;  // default
}

std::string CecStateToString(CecState value) {
    switch (value) {
        case CecState::Active: return "active";
        case CecState::Inactive: return "inactive";
        case CecState::Unsupported: return "unsupported";
    }
    return "active";  // default
}

CecState CecStateFromString(const std::string& str) {
    if (str == "active") return CecState::Active;
    if (str == "inactive") return CecState::Inactive;
    if (str == "unsupported") return CecState::Unsupported;
    return CecState::Active;  // default
}

std::string RefreshRateToString(RefreshRate value) {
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

RefreshRate RefreshRateFromString(const std::string& str) {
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

std::string ColorDepthToString(ColorDepth value) {
    switch (value) {
        case ColorDepth::_0: return "0";
        case ColorDepth::_8: return "8";
        case ColorDepth::_10: return "10";
        case ColorDepth::_12: return "12";
    }
    return "0";  // default
}

ColorDepth ColorDepthFromString(const std::string& str) {
    if (str == "0") return ColorDepth::_0;
    if (str == "8") return ColorDepth::_8;
    if (str == "10") return ColorDepth::_10;
    if (str == "12") return ColorDepth::_12;
    return ColorDepth::_0;  // default
}

std::string ColorFormatToString(ColorFormat value) {
    switch (value) {
        case ColorFormat::Ycbcr420: return "ycbcr420";
        case ColorFormat::Ycbcr422: return "ycbcr422";
        case ColorFormat::Ycbcr444: return "ycbcr444";
        case ColorFormat::Rgb444: return "rgb444";
        case ColorFormat::None: return "none";
    }
    return "ycbcr420";  // default
}

ColorFormat ColorFormatFromString(const std::string& str) {
    if (str == "ycbcr420") return ColorFormat::Ycbcr420;
    if (str == "ycbcr422") return ColorFormat::Ycbcr422;
    if (str == "ycbcr444") return ColorFormat::Ycbcr444;
    if (str == "rgb444") return ColorFormat::Rgb444;
    if (str == "none") return ColorFormat::None;
    return ColorFormat::Ycbcr420;  // default
}

std::string ColorimetryToString(Colorimetry value) {
    switch (value) {
        case Colorimetry::Bt2020rgb: return "bt2020rgb";
        case Colorimetry::Bt2020ycc: return "bt2020ycc";
        case Colorimetry::Bt709: return "bt709";
        case Colorimetry::Oprgb: return "oprgb";
        case Colorimetry::None: return "none";
    }
    return "bt2020rgb";  // default
}

Colorimetry ColorimetryFromString(const std::string& str) {
    if (str == "bt2020rgb") return Colorimetry::Bt2020rgb;
    if (str == "bt2020ycc") return Colorimetry::Bt2020ycc;
    if (str == "bt709") return Colorimetry::Bt709;
    if (str == "oprgb") return Colorimetry::Oprgb;
    if (str == "none") return Colorimetry::None;
    return Colorimetry::Bt2020rgb;  // default
}

std::string DynamicRangeToString(DynamicRange value) {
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

DynamicRange DynamicRangeFromString(const std::string& str) {
    if (str == "hdr10") return DynamicRange::Hdr10;
    if (str == "hdr10plus") return DynamicRange::Hdr10plus;
    if (str == "dolbyVision") return DynamicRange::DolbyVision;
    if (str == "hlg") return DynamicRange::Hlg;
    if (str == "sdr") return DynamicRange::Sdr;
    if (str == "none") return DynamicRange::None;
    return DynamicRange::Hdr10;  // default
}

std::string QuantizationRangeToString(QuantizationRange value) {
    switch (value) {
        case QuantizationRange::Limited: return "limited";
        case QuantizationRange::Full: return "full";
        case QuantizationRange::None: return "none";
    }
    return "limited";  // default
}

QuantizationRange QuantizationRangeFromString(const std::string& str) {
    if (str == "limited") return QuantizationRange::Limited;
    if (str == "full") return QuantizationRange::Full;
    if (str == "none") return QuantizationRange::None;
    return QuantizationRange::Limited;  // default
}

std::string FollowSourceFrameRateToString(FollowSourceFrameRate value) {
    switch (value) {
        case FollowSourceFrameRate::Disabled: return "disabled";
        case FollowSourceFrameRate::Manual: return "manual";
        case FollowSourceFrameRate::Auto: return "auto";
    }
    return "disabled";  // default
}

FollowSourceFrameRate FollowSourceFrameRateFromString(const std::string& str) {
    if (str == "disabled") return FollowSourceFrameRate::Disabled;
    if (str == "manual") return FollowSourceFrameRate::Manual;
    if (str == "auto") return FollowSourceFrameRate::Auto;
    return FollowSourceFrameRate::Disabled;  // default
}

void VideoResolution::write(FireboltObject& object) const {
    object.set("width", width);
    object.set("height", height);
}

void VideoResolution::read(const FireboltObject& object) {
    if (object.has("width")) {
        width = object.getUint64("width");
    }
    if (object.has("height")) {
        height = object.getUint64("height");
    }
}

struct VideoResolutionSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}

    static VideoResolution parseVideoResolution(const std::string& json) {
        VideoResolution result{};
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        result.read(obj);
        return result;
    }
};

VideoResolutionSubscription::VideoResolutionSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

VideoResolutionSubscription::~VideoResolutionSubscription() = default;

VideoResolutionSubscription::VideoResolutionSubscription(VideoResolutionSubscription&&) noexcept = default;
VideoResolutionSubscription& VideoResolutionSubscription::operator=(VideoResolutionSubscription&&) noexcept = default;

bool VideoResolutionSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool VideoResolutionSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool VideoResolutionSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void VideoResolutionSubscription::OnEvent(std::function<void(const VideoResolution&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(VideoResolution{}, true);
            return;
        }
        callback(Impl::parseVideoResolution(message), false);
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


struct HdcpTypeSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}
};

HdcpTypeSubscription::HdcpTypeSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

HdcpTypeSubscription::~HdcpTypeSubscription() = default;

HdcpTypeSubscription::HdcpTypeSubscription(HdcpTypeSubscription&&) noexcept = default;
HdcpTypeSubscription& HdcpTypeSubscription::operator=(HdcpTypeSubscription&&) noexcept = default;

bool HdcpTypeSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool HdcpTypeSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool HdcpTypeSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void HdcpTypeSubscription::OnEvent(std::function<void(const HdcpType&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(HdcpType::None, true);
            return;
        }
        callback(HdcpTypeFromString(common::detail::ExtractStringPayload(message)), false);
    });
}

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




// VideoResolutionOperation implementation
struct VideoResolutionOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    VideoResolution parseResolution(const std::string& json) const {
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        VideoResolution result{};
        result.read(obj);
        return result;
    }
};

VideoResolutionOperation::VideoResolutionOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

VideoResolutionOperation::~VideoResolutionOperation() = default;

VideoResolution VideoResolutionOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseResolution(json);
}

void VideoResolutionOperation::Then(std::function<void(const VideoResolution&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseResolution(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void VideoResolutionOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

struct VideoOutput::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::videooutput::VideoOutput::VideoOutput(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::videooutput::VideoOutput::~VideoOutput() = default;

VideoResolutionOperation firebolt::core::videooutput::VideoOutput::GetResolution()
{
    return VideoResolutionOperation(m_impl->client->Send("videooutput.resolution", "{}"));
}

StringOperation firebolt::core::videooutput::VideoOutput::GetHdcp()
{
    return StringOperation(m_impl->client->Send("videooutput.hdcp", "{}"));
}

StringOperation firebolt::core::videooutput::VideoOutput::GetCecstate()
{
    return StringOperation(m_impl->client->Send("videooutput.cecState", "{}"));
}

StringOperation firebolt::core::videooutput::VideoOutput::GetRefreshrate()
{
    return StringOperation(m_impl->client->Send("videooutput.refreshRate", "{}"));
}

StringOperation firebolt::core::videooutput::VideoOutput::GetColordepth()
{
    return StringOperation(m_impl->client->Send("videooutput.colorDepth", "{}"));
}

StringOperation firebolt::core::videooutput::VideoOutput::GetColorformat()
{
    return StringOperation(m_impl->client->Send("videooutput.colorFormat", "{}"));
}

StringOperation firebolt::core::videooutput::VideoOutput::GetColorimetry()
{
    return StringOperation(m_impl->client->Send("videooutput.colorimetry", "{}"));
}

StringOperation firebolt::core::videooutput::VideoOutput::GetDynamicrange()
{
    return StringOperation(m_impl->client->Send("videooutput.dynamicRange", "{}"));
}

StringOperation firebolt::core::videooutput::VideoOutput::GetQuantizationrange()
{
    return StringOperation(m_impl->client->Send("videooutput.quantizationRange", "{}"));
}

StringOperation firebolt::core::videooutput::VideoOutput::GetFollowsourceframerate()
{
    return StringOperation(m_impl->client->Send("videooutput.followSourceFrameRate", "{}"));
}

VideoResolutionSubscription firebolt::core::videooutput::VideoOutput::OnResolutionChanged(std::function<void(const VideoResolution&, bool)> listener)
{
    return VideoResolutionSubscription(m_impl->client->Subscribe("videooutput.onResolutionChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(VideoResolution{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        VideoResolution result{};
        result.read(obj);
        listener(result, false);
    }));
}

HdcpTypeSubscription firebolt::core::videooutput::VideoOutput::OnHdcpChanged(std::function<void(const HdcpType&, bool)> listener)
{
    return HdcpTypeSubscription(m_impl->client->Subscribe("videooutput.onHdcpChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(HdcpType::None, true);
            return;
        }
        listener(HdcpTypeFromString(common::detail::ExtractStringPayload(message)), false);
    }));
}

IVideoOutput& GetVideoOutputHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(IVideoOutput), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<VideoOutput>(std::make_shared<VideoOutput>(client));
    });
    return *static_cast<IVideoOutput*>(instance.get());
}


} // namespace videooutput
} // namespace core
} // namespace firebolt
