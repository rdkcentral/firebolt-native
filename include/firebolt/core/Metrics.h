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

std::string ErrorTypeToString(ErrorType value);
ErrorType ErrorTypeFromString(const std::string& str);

struct StartContentParams : public FireboltModel<StartContentParams> {
    std::string entityId;
    shared::AgePolicy agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct StopContentParams : public FireboltModel<StopContentParams> {
    std::string entityId;
    shared::AgePolicy agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct PageParams : public FireboltModel<PageParams> {
    std::string pageId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct ErrorParams : public FireboltModel<ErrorParams> {
    ErrorType type;
    std::string code;
    std::string description;
    bool visible;
    std::optional<FireboltObject> parameters;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaLoadStartParams : public FireboltModel<MediaLoadStartParams> {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaPlayParams : public FireboltModel<MediaPlayParams> {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaPlayingParams : public FireboltModel<MediaPlayingParams> {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaPauseParams : public FireboltModel<MediaPauseParams> {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaWaitingParams : public FireboltModel<MediaWaitingParams> {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaSeekingParams : public FireboltModel<MediaSeekingParams> {
    std::string entityId;
    double target;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaSeekedParams : public FireboltModel<MediaSeekedParams> {
    std::string entityId;
    double position;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaRateChangedParams : public FireboltModel<MediaRateChangedParams> {
    std::string entityId;
    double rate;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaRenditionChangedParams : public FireboltModel<MediaRenditionChangedParams> {
    std::string entityId;
    double bitrate;
    double width;
    double height;
    std::optional<std::string> profile;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct MediaEndedParams : public FireboltModel<MediaEndedParams> {
    std::string entityId;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct EventParams : public FireboltModel<EventParams> {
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

struct AppInfoParams : public FireboltModel<AppInfoParams> {
    AppInfoParamsBuild build;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};


class IMetrics {
public:
    virtual ~IMetrics() = default;

    virtual FireboltOperation<void> Ready() = 0;

    virtual FireboltOperation<void> Signin() = 0;

    virtual FireboltOperation<void> Signout() = 0;

    virtual FireboltOperation<void> Startcontent(const StartContentParams& params) = 0;

    virtual FireboltOperation<void> Stopcontent(const StopContentParams& params) = 0;

    virtual FireboltOperation<void> Page(const PageParams& params) = 0;

    virtual FireboltOperation<void> Error(const ErrorParams& params) = 0;

    virtual FireboltOperation<void> Medialoadstart(const MediaLoadStartParams& params) = 0;

    virtual FireboltOperation<void> Mediaplay(const MediaPlayParams& params) = 0;

    virtual FireboltOperation<void> Mediaplaying(const MediaPlayingParams& params) = 0;

    virtual FireboltOperation<void> Mediapause(const MediaPauseParams& params) = 0;

    virtual FireboltOperation<void> Mediawaiting(const MediaWaitingParams& params) = 0;

    virtual FireboltOperation<void> Mediaseeking(const MediaSeekingParams& params) = 0;

    virtual FireboltOperation<void> Mediaseeked(const MediaSeekedParams& params) = 0;

    virtual FireboltOperation<void> Mediaratechanged(const MediaRateChangedParams& params) = 0;

    virtual FireboltOperation<void> Mediarenditionchanged(const MediaRenditionChangedParams& params) = 0;

    virtual FireboltOperation<void> Mediaended(const MediaEndedParams& params) = 0;

    virtual FireboltOperation<void> Event(const EventParams& params) = 0;

    virtual FireboltOperation<void> Appinfo(AppInfoParamsBuild build) = 0;

};


class Metrics : public IMetrics {
public:
    explicit Metrics(core::FireboltClient& client);

    FireboltOperation<void> Ready() ;

    FireboltOperation<void> Signin() ;

    FireboltOperation<void> Signout() ;

    FireboltOperation<void> Startcontent(const StartContentParams& params) ;

    FireboltOperation<void> Stopcontent(const StopContentParams& params) ;

    FireboltOperation<void> Page(const PageParams& params) ;

    FireboltOperation<void> Error(const ErrorParams& params) ;

    FireboltOperation<void> Medialoadstart(const MediaLoadStartParams& params) ;

    FireboltOperation<void> Mediaplay(const MediaPlayParams& params) ;

    FireboltOperation<void> Mediaplaying(const MediaPlayingParams& params) ;

    FireboltOperation<void> Mediapause(const MediaPauseParams& params) ;

    FireboltOperation<void> Mediawaiting(const MediaWaitingParams& params) ;

    FireboltOperation<void> Mediaseeking(const MediaSeekingParams& params) ;

    FireboltOperation<void> Mediaseeked(const MediaSeekedParams& params) ;

    FireboltOperation<void> Mediaratechanged(const MediaRateChangedParams& params) ;

    FireboltOperation<void> Mediarenditionchanged(const MediaRenditionChangedParams& params) ;

    FireboltOperation<void> Mediaended(const MediaEndedParams& params) ;

    FireboltOperation<void> Event(const EventParams& params) ;

    FireboltOperation<void> Appinfo(AppInfoParamsBuild build) ;

protected:
    core::FireboltClient& m_client;

private:
};


IMetrics& GetMetricsHandle(core::FireboltClient& client);

} // namespace metrics
} // namespace core
} // namespace firebolt
