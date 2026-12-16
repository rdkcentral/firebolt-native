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
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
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

// Primitive type definition
using FireboltString = std::string;

enum class ErrorType {
    Network,  // Network-related error
    Media,  // Media playback error
    Restriction,  // Content restriction error
    Entitlement,  // Content entitlement/auth error
    Other,  // Other or uncategorized error
};

std::string ErrorTypeToString(ErrorType value);
ErrorType ErrorTypeFromString(const std::string& str);

struct StartContentParams {
    std::string entityId;
    shared::AgePolicy agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct StopContentParams {
    std::string entityId;
    shared::AgePolicy agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct PageParams {
    std::string pageId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct ErrorParams {
    ErrorType type;
    std::string code;
    std::string description;
    bool visible;
    std::optional<FireboltObject> parameters;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaLoadStartParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaPlayParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaPlayingParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaPauseParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaWaitingParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaSeekingParams {
    std::string entityId;
    double target;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaSeekedParams {
    std::string entityId;
    double position;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaRateChangedParams {
    std::string entityId;
    double rate;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaRenditionChangedParams {
    std::string entityId;
    double bitrate;
    double width;
    double height;
    std::optional<std::string> profile;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaEndedParams {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct EventParams {
    std::string schema;
    std::string data;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct AppInfoParamsBuild {
    std::string build;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct AppInfoParams {
    AppInfoParamsBuild build;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};


class IMetrics {
public:
    virtual ~IMetrics() = default;

    virtual FireboltOperation Ready() = 0;

    virtual FireboltOperation Signin() = 0;

    virtual FireboltOperation Signout() = 0;

    virtual FireboltOperation Startcontent(const StartContentParams& params) = 0;

    virtual FireboltOperation Stopcontent(const StopContentParams& params) = 0;

    virtual FireboltOperation Page(const PageParams& params) = 0;

    virtual FireboltOperation Error(const ErrorParams& params) = 0;

    virtual FireboltOperation Medialoadstart(const MediaLoadStartParams& params) = 0;

    virtual FireboltOperation Mediaplay(const MediaPlayParams& params) = 0;

    virtual FireboltOperation Mediaplaying(const MediaPlayingParams& params) = 0;

    virtual FireboltOperation Mediapause(const MediaPauseParams& params) = 0;

    virtual FireboltOperation Mediawaiting(const MediaWaitingParams& params) = 0;

    virtual FireboltOperation Mediaseeking(const MediaSeekingParams& params) = 0;

    virtual FireboltOperation Mediaseeked(const MediaSeekedParams& params) = 0;

    virtual FireboltOperation Mediaratechanged(const MediaRateChangedParams& params) = 0;

    virtual FireboltOperation Mediarenditionchanged(const MediaRenditionChangedParams& params) = 0;

    virtual FireboltOperation Mediaended(const MediaEndedParams& params) = 0;

    virtual FireboltOperation Event(const EventParams& params) = 0;

    virtual FireboltOperation Appinfo(AppInfoParamsBuild build) = 0;

};


class Metrics : public IMetrics {
public:
    explicit Metrics(core::FireboltClient& client);

    ~Metrics();

    FireboltOperation Ready();

    FireboltOperation Signin();

    FireboltOperation Signout();

    FireboltOperation Startcontent(const StartContentParams& params);

    FireboltOperation Stopcontent(const StopContentParams& params);

    FireboltOperation Page(const PageParams& params);

    FireboltOperation Error(const ErrorParams& params);

    FireboltOperation Medialoadstart(const MediaLoadStartParams& params);

    FireboltOperation Mediaplay(const MediaPlayParams& params);

    FireboltOperation Mediaplaying(const MediaPlayingParams& params);

    FireboltOperation Mediapause(const MediaPauseParams& params);

    FireboltOperation Mediawaiting(const MediaWaitingParams& params);

    FireboltOperation Mediaseeking(const MediaSeekingParams& params);

    FireboltOperation Mediaseeked(const MediaSeekedParams& params);

    FireboltOperation Mediaratechanged(const MediaRateChangedParams& params);

    FireboltOperation Mediarenditionchanged(const MediaRenditionChangedParams& params);

    FireboltOperation Mediaended(const MediaEndedParams& params);

    FireboltOperation Event(const EventParams& params);

    FireboltOperation Appinfo(AppInfoParamsBuild build);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


IMetrics& GetMetricsHandle(core::FireboltClient& client);

} // namespace metrics
} // namespace core
} // namespace firebolt
