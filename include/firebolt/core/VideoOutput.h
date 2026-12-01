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

virtual FireboltSubscription OnResolutionChanged(std::function<void(const VideoResolution&, bool cancelled)> listener) = 0;

virtual FireboltSubscription OnHdcpChanged(std::function<void(const HdcpType&, bool cancelled)> listener) = 0;

};

class VideoOutput : public IVideoOutput {
public:
    explicit VideoOutput(core::FireboltClient& client)
        : m_client(client)
    {{
    }}

    FireboltOperation<VideoResolution> GetResolution() override
    {{
        return m_client.Send<VideoResolution>("videooutput.resolution", FireboltObject{});
    }}

    FireboltOperation<std::string> GetHdcp() override
    {{
        return m_client.Send<std::string>("videooutput.hdcp", FireboltObject{});
    }}

    FireboltSubscription OnResolutionChanged(std::function<void(const VideoResolution&, bool cancelled)> listener) override
    {{
        return m_client.Subscribe<VideoResolution>("videooutput.onResolutionChanged", [listener](const VideoResolution& value, bool cancelled) {
            listener(value, cancelled);
        });
    }}

    FireboltSubscription OnHdcpChanged(std::function<void(const HdcpType&, bool cancelled)> listener) override
    {{
        return m_client.Subscribe<std::string>("videooutput.onHdcpChanged", [listener](const std::string& value, bool cancelled) {
            listener(HdcpTypeFromString(value), cancelled);
        });
    }}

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
