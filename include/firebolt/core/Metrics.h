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
#include <firebolt/core/Shared.h>

namespace firebolt {
namespace core {
namespace metrics {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class ErrorType {
    Network,  // Network-related error
    Media,  // Media playback error
    Restriction,  // Content restriction error
    Entitlement,  // Content entitlement/auth error
    Other,  // Other or uncategorized error
};

inline static std::string ErrorTypeToString(ErrorType value) {
    switch (value) {
        case ErrorType::Network: return "network";
        case ErrorType::Media: return "media";
        case ErrorType::Restriction: return "restriction";
        case ErrorType::Entitlement: return "entitlement";
        case ErrorType::Other: return "other";
    }
    return "network";  // default
}

inline static ErrorType ErrorTypeFromString(const std::string& str) {
    if (str == "network") return ErrorType::Network;
    if (str == "media") return ErrorType::Media;
    if (str == "restriction") return ErrorType::Restriction;
    if (str == "entitlement") return ErrorType::Entitlement;
    if (str == "other") return ErrorType::Other;
    return ErrorType::Network;  // default
}

struct StartContentParams {
    std::string entityId;
    shared::AgePolicy agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy));
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct StopContentParams {
    std::string entityId;
    shared::AgePolicy agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy));
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct PageParams {
    std::string pageId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("pageId", pageId);
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("pageId")) {
            pageId = object.get<std::string>("pageId");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct ErrorParams {
    ErrorType type;
    std::string code;
    std::string description;
    bool visible;
    std::optional<FireboltObject> parameters;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("type", ErrorTypeToString(type));
        object.set<std::string>("code", code);
        object.set<std::string>("description", description);
        object.set<bool>("visible", visible);
        if (parameters.has_value()) {
            object.setObject("parameters", parameters.value());
        }
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("type")) {
            type = ErrorTypeFromString(object.get<std::string>("type"));
        }
        if (object.has("code")) {
            code = object.get<std::string>("code");
        }
        if (object.has("description")) {
            description = object.get<std::string>("description");
        }
        if (object.has("visible")) {
            visible = object.get<bool>("visible");
        }
        if (object.has("parameters")) {
            parameters = object.getObject("parameters");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct MediaLoadStartParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct MediaPlayParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct MediaPlayingParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct MediaPauseParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct MediaWaitingParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct MediaSeekingParams {
    std::string entityId;
    double target;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        object.set<double>("target", target);
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("target")) {
            target = object.get<double>("target");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct MediaSeekedParams {
    std::string entityId;
    double position;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        object.set<double>("position", position);
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("position")) {
            position = object.get<double>("position");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct MediaRateChangedParams {
    std::string entityId;
    double rate;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        object.set<double>("rate", rate);
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("rate")) {
            rate = object.get<double>("rate");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct MediaRenditionChangedParams {
    std::string entityId;
    double bitrate;
    double width;
    double height;
    std::optional<std::string> profile;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        object.set<double>("bitrate", bitrate);
        object.set<double>("width", width);
        object.set<double>("height", height);
        if (profile.has_value()) {
            object.set<std::string>("profile", profile.value());
        }
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("bitrate")) {
            bitrate = object.get<double>("bitrate");
        }
        if (object.has("width")) {
            width = object.get<double>("width");
        }
        if (object.has("height")) {
            height = object.get<double>("height");
        }
        if (object.has("profile")) {
            profile = object.get<std::string>("profile");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct MediaEndedParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("entityId", entityId);
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("entityId")) {
            entityId = object.get<std::string>("entityId");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct EventParams {
    std::string schema;
    std::string data;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const {
        object.set<std::string>("schema", schema);
        object.set<std::string>("data", data);
        if (agePolicy.has_value()) {
            object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("schema")) {
            schema = object.get<std::string>("schema");
        }
        if (object.has("data")) {
            data = object.get<std::string>("data");
        }
        if (object.has("agePolicy")) {
            agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
        }
    }
};
struct AppInfoParamsBuild {
    std::string build;

    void write(FireboltObject& object) const {
        object.set<std::string>("build", build);
    }

    void read(const FireboltObject& object) {
        if (object.has("build")) {
            build = object.get<std::string>("build");
        }
    }
};

struct AppInfoParams {
    AppInfoParamsBuild build;

    void write(FireboltObject& object) const {
        FireboltObject nested_build;
        build.write(nested_build);
        object.setObject("build", nested_build);
    }

    void read(const FireboltObject& object) {
        if (object.has("build")) {
            build.read(object.getObject("build"));
        }
    }
};


class IMetrics {
public:
    virtual ~IMetrics() = default;

    virtual FireboltOperation<void> Ready() = 0;

    virtual FireboltOperation<void> Signin() = 0;

    virtual FireboltOperation<void> Signout() = 0;

    virtual FireboltOperation<void> Startcontent(std::string entityId, shared::AgePolicy agePolicy) = 0;

    virtual FireboltOperation<void> Stopcontent(std::string entityId, shared::AgePolicy agePolicy) = 0;

    virtual FireboltOperation<void> Page(std::string pageId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Error(ErrorType type, std::string code, std::string description, bool visible, std::optional<FireboltObject> parameters = std::nullopt, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Medialoadstart(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Mediaplay(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Mediaplaying(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Mediapause(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Mediawaiting(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Mediaseeking(std::string entityId, double target, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Mediaseeked(std::string entityId, double position, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Mediaratechanged(std::string entityId, double rate, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Mediarenditionchanged(std::string entityId, double bitrate, double width, double height, std::optional<std::string> profile = std::nullopt, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Mediaended(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Event(std::string schema, std::string data, std::optional<shared::AgePolicy> agePolicy = std::nullopt) = 0;

    virtual FireboltOperation<void> Appinfo(AppInfoParamsBuild build) = 0;

};

class Metrics : public IMetrics {
public:
    explicit Metrics(core::FireboltClient& client)
        : m_client(client)
    {{
    }}

    FireboltOperation<void> Ready() override
    {{
        return m_client.Send<void>("metrics.ready", FireboltObject{});
    }}

    FireboltOperation<void> Signin() override
    {{
        return m_client.Send<void>("metrics.signIn", FireboltObject{});
    }}

    FireboltOperation<void> Signout() override
    {{
        return m_client.Send<void>("metrics.signOut", FireboltObject{});
    }}

    FireboltOperation<void> Startcontent(std::string entityId, shared::AgePolicy agePolicy) override
    {{
        StartContentParams params;
        params.entityId = entityId;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.startContent", request);
    }}

    FireboltOperation<void> Stopcontent(std::string entityId, shared::AgePolicy agePolicy) override
    {{
        StopContentParams params;
        params.entityId = entityId;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.stopContent", request);
    }}

    FireboltOperation<void> Page(std::string pageId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        PageParams params;
        params.pageId = pageId;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.page", request);
    }}

    FireboltOperation<void> Error(ErrorType type, std::string code, std::string description, bool visible, std::optional<FireboltObject> parameters = std::nullopt, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        ErrorParams params;
        params.type = type;
        params.code = code;
        params.description = description;
        params.visible = visible;
        params.parameters = parameters;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.error", request);
    }}

    FireboltOperation<void> Medialoadstart(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        MediaLoadStartParams params;
        params.entityId = entityId;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.mediaLoadStart", request);
    }}

    FireboltOperation<void> Mediaplay(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        MediaPlayParams params;
        params.entityId = entityId;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.mediaPlay", request);
    }}

    FireboltOperation<void> Mediaplaying(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        MediaPlayingParams params;
        params.entityId = entityId;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.mediaPlaying", request);
    }}

    FireboltOperation<void> Mediapause(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        MediaPauseParams params;
        params.entityId = entityId;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.mediaPause", request);
    }}

    FireboltOperation<void> Mediawaiting(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        MediaWaitingParams params;
        params.entityId = entityId;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.mediaWaiting", request);
    }}

    FireboltOperation<void> Mediaseeking(std::string entityId, double target, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        MediaSeekingParams params;
        params.entityId = entityId;
        params.target = target;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.mediaSeeking", request);
    }}

    FireboltOperation<void> Mediaseeked(std::string entityId, double position, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        MediaSeekedParams params;
        params.entityId = entityId;
        params.position = position;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.mediaSeeked", request);
    }}

    FireboltOperation<void> Mediaratechanged(std::string entityId, double rate, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        MediaRateChangedParams params;
        params.entityId = entityId;
        params.rate = rate;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.mediaRateChanged", request);
    }}

    FireboltOperation<void> Mediarenditionchanged(std::string entityId, double bitrate, double width, double height, std::optional<std::string> profile = std::nullopt, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        MediaRenditionChangedParams params;
        params.entityId = entityId;
        params.bitrate = bitrate;
        params.width = width;
        params.height = height;
        params.profile = profile;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.mediaRenditionChanged", request);
    }}

    FireboltOperation<void> Mediaended(std::string entityId, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        MediaEndedParams params;
        params.entityId = entityId;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.mediaEnded", request);
    }}

    FireboltOperation<void> Event(std::string schema, std::string data, std::optional<shared::AgePolicy> agePolicy = std::nullopt) override
    {{
        EventParams params;
        params.schema = schema;
        params.data = data;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.event", request);
    }}

    FireboltOperation<void> Appinfo(AppInfoParamsBuild build) override
    {{
        AppInfoParams params;
        params.build = build;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("metrics.appInfo", request);
    }}

private:
    core::FireboltClient& m_client;
};

inline IMetrics& MetricsInterface(core::FireboltClient& client)
{
    return client.GetInterface<Metrics>();
}

} // namespace metrics
} // namespace core
} // namespace firebolt
