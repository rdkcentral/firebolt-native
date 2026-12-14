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

#include "firebolt/core/Metrics.h"

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace core {
namespace metrics {

using common::FireboltObject;

std::string ErrorTypeToString(ErrorType value) {
    switch (value) {
        case ErrorType::Network: return "network";
        case ErrorType::Media: return "media";
        case ErrorType::Restriction: return "restriction";
        case ErrorType::Entitlement: return "entitlement";
        case ErrorType::Other: return "other";
    }
    return "network";  // default
}

ErrorType ErrorTypeFromString(const std::string& str) {
    if (str == "network") return ErrorType::Network;
    if (str == "media") return ErrorType::Media;
    if (str == "restriction") return ErrorType::Restriction;
    if (str == "entitlement") return ErrorType::Entitlement;
    if (str == "other") return ErrorType::Other;
    return ErrorType::Network;  // default
}

void firebolt::core::metrics::StartContentParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy));
}

void firebolt::core::metrics::StartContentParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get<std::string>("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}
void firebolt::core::metrics::StopContentParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy));
}

void firebolt::core::metrics::StopContentParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get<std::string>("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}
void firebolt::core::metrics::PageParams::write(FireboltObject& object) const {
    object.set<std::string>("pageId", pageId);
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::PageParams::read(const FireboltObject& object) {
    if (object.has("pageId")) {
        pageId = object.get<std::string>("pageId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}
void firebolt::core::metrics::ErrorParams::write(FireboltObject& object) const {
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

void firebolt::core::metrics::ErrorParams::read(const FireboltObject& object) {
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
void firebolt::core::metrics::MediaLoadStartParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaLoadStartParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get<std::string>("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}
void firebolt::core::metrics::MediaPlayParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaPlayParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get<std::string>("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}
void firebolt::core::metrics::MediaPlayingParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaPlayingParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get<std::string>("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}
void firebolt::core::metrics::MediaPauseParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaPauseParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get<std::string>("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}
void firebolt::core::metrics::MediaWaitingParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaWaitingParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get<std::string>("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}
void firebolt::core::metrics::MediaSeekingParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    object.set<double>("target", target);
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaSeekingParams::read(const FireboltObject& object) {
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
void firebolt::core::metrics::MediaSeekedParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    object.set<double>("position", position);
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaSeekedParams::read(const FireboltObject& object) {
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
void firebolt::core::metrics::MediaRateChangedParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    object.set<double>("rate", rate);
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaRateChangedParams::read(const FireboltObject& object) {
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
void firebolt::core::metrics::MediaRenditionChangedParams::write(FireboltObject& object) const {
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

void firebolt::core::metrics::MediaRenditionChangedParams::read(const FireboltObject& object) {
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
void firebolt::core::metrics::MediaEndedParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaEndedParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get<std::string>("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}
void firebolt::core::metrics::EventParams::write(FireboltObject& object) const {
    object.set<std::string>("schema", schema);
    object.set<std::string>("data", data);
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::EventParams::read(const FireboltObject& object) {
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
void AppInfoParamsBuild::write(FireboltObject& object) const {
    object.set<std::string>("build", build);
}

void AppInfoParamsBuild::read(const FireboltObject& object) {
    if (object.has("build")) {
        build = object.get<std::string>("build");
    }
}

void firebolt::core::metrics::AppInfoParams::write(FireboltObject& object) const {
    FireboltObject nested_build;
    build.write(nested_build);
    object.setObject("build", nested_build);
}

void firebolt::core::metrics::AppInfoParams::read(const FireboltObject& object) {
    if (object.has("build")) {
        build.read(object.getObject("build"));
    }
}



firebolt::core::metrics::Metrics::Metrics(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Ready()
{
    return m_client.Send<void>("metrics.ready", FireboltObject{});
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Signin()
{
    return m_client.Send<void>("metrics.signIn", FireboltObject{});
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Signout()
{
    return m_client.Send<void>("metrics.signOut", FireboltObject{});
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Startcontent(const StartContentParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.startContent", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Stopcontent(const StopContentParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.stopContent", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Page(const PageParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.page", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Error(const ErrorParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.error", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Medialoadstart(const MediaLoadStartParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.mediaLoadStart", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Mediaplay(const MediaPlayParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.mediaPlay", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Mediaplaying(const MediaPlayingParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.mediaPlaying", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Mediapause(const MediaPauseParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.mediaPause", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Mediawaiting(const MediaWaitingParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.mediaWaiting", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Mediaseeking(const MediaSeekingParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.mediaSeeking", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Mediaseeked(const MediaSeekedParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.mediaSeeked", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Mediaratechanged(const MediaRateChangedParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.mediaRateChanged", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Mediarenditionchanged(const MediaRenditionChangedParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.mediaRenditionChanged", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Mediaended(const MediaEndedParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.mediaEnded", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Event(const EventParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("metrics.event", request);
}

FireboltOperation<void> firebolt::core::metrics::Metrics::Appinfo(AppInfoParamsBuild build)
{
    FireboltObject request;
    build.write(request);
    return m_client.Send<void>("metrics.appInfo", request);
}

IMetrics& GetMetricsHandle(core::FireboltClient& client)
{
    return static_cast<IMetrics&>(client.GetInterface<Metrics>());
}


} // namespace metrics
} // namespace core
} // namespace firebolt
