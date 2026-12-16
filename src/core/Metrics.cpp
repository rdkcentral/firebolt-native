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
#include <firebolt/common/FireboltOperation.h>
#include <mutex>
#include <unordered_map>

namespace firebolt {
namespace core {
namespace metrics {

using common::FireboltObject;
using common::FireboltOperation;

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
    object.set("entityId", entityId);
    object.set("agePolicy", shared::AgePolicyToString(agePolicy));
}

void firebolt::core::metrics::StartContentParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::StopContentParams::write(FireboltObject& object) const {
    object.set("entityId", entityId);
    object.set("agePolicy", shared::AgePolicyToString(agePolicy));
}

void firebolt::core::metrics::StopContentParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::PageParams::write(FireboltObject& object) const {
    object.set("pageId", pageId);
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::PageParams::read(const FireboltObject& object) {
    if (object.has("pageId")) {
        pageId = object.get("pageId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::ErrorParams::write(FireboltObject& object) const {
    object.set("type", ErrorTypeToString(type));
    object.set("code", code);
    object.set("description", description);
    object.set("visible", visible);
    if (parameters.has_value()) {
        object.setObject("parameters", parameters.value());
    }
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::ErrorParams::read(const FireboltObject& object) {
    if (object.has("type")) {
        type = ErrorTypeFromString(object.get("type"));
    }
    if (object.has("code")) {
        code = object.get("code");
    }
    if (object.has("description")) {
        description = object.get("description");
    }
    if (object.has("visible")) {
        visible = object.getBool("visible");
    }
    if (object.has("parameters")) {
        parameters = object.getObject("parameters");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::MediaLoadStartParams::write(FireboltObject& object) const {
    object.set("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaLoadStartParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::MediaPlayParams::write(FireboltObject& object) const {
    object.set("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaPlayParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::MediaPlayingParams::write(FireboltObject& object) const {
    object.set("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaPlayingParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::MediaPauseParams::write(FireboltObject& object) const {
    object.set("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaPauseParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::MediaWaitingParams::write(FireboltObject& object) const {
    object.set("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaWaitingParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::MediaSeekingParams::write(FireboltObject& object) const {
    object.set("entityId", entityId);
    object.set("target", target);
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaSeekingParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("target")) {
        target = object.getDouble("target");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::MediaSeekedParams::write(FireboltObject& object) const {
    object.set("entityId", entityId);
    object.set("position", position);
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaSeekedParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("position")) {
        position = object.getDouble("position");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::MediaRateChangedParams::write(FireboltObject& object) const {
    object.set("entityId", entityId);
    object.set("rate", rate);
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaRateChangedParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("rate")) {
        rate = object.getDouble("rate");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::MediaRenditionChangedParams::write(FireboltObject& object) const {
    object.set("entityId", entityId);
    object.set("bitrate", bitrate);
    object.set("width", width);
    object.set("height", height);
    if (profile.has_value()) {
        object.set("profile", profile.value());
    }
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaRenditionChangedParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("bitrate")) {
        bitrate = object.getDouble("bitrate");
    }
    if (object.has("width")) {
        width = object.getDouble("width");
    }
    if (object.has("height")) {
        height = object.getDouble("height");
    }
    if (object.has("profile")) {
        profile = object.get("profile");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::MediaEndedParams::write(FireboltObject& object) const {
    object.set("entityId", entityId);
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::MediaEndedParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void firebolt::core::metrics::EventParams::write(FireboltObject& object) const {
    object.set("schema", schema);
    object.set("data", data);
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::metrics::EventParams::read(const FireboltObject& object) {
    if (object.has("schema")) {
        schema = object.get("schema");
    }
    if (object.has("data")) {
        data = object.get("data");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}
void AppInfoParamsBuild::write(FireboltObject& object) const {
    object.set("build", build);
}

void AppInfoParamsBuild::read(const FireboltObject& object) {
    if (object.has("build")) {
        build = object.get("build");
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

struct Metrics::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::metrics::Metrics::Metrics(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::metrics::Metrics::~Metrics() = default;

FireboltOperation firebolt::core::metrics::Metrics::Ready()
{
    return m_impl->client->Send("metrics.ready", "{}");
}

FireboltOperation firebolt::core::metrics::Metrics::Signin()
{
    return m_impl->client->Send("metrics.signIn", "{}");
}

FireboltOperation firebolt::core::metrics::Metrics::Signout()
{
    return m_impl->client->Send("metrics.signOut", "{}");
}

FireboltOperation firebolt::core::metrics::Metrics::Startcontent(const StartContentParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.startContent", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Stopcontent(const StopContentParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.stopContent", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Page(const PageParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.page", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Error(const ErrorParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.error", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Medialoadstart(const MediaLoadStartParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.mediaLoadStart", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Mediaplay(const MediaPlayParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.mediaPlay", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Mediaplaying(const MediaPlayingParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.mediaPlaying", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Mediapause(const MediaPauseParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.mediaPause", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Mediawaiting(const MediaWaitingParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.mediaWaiting", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Mediaseeking(const MediaSeekingParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.mediaSeeking", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Mediaseeked(const MediaSeekedParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.mediaSeeked", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Mediaratechanged(const MediaRateChangedParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.mediaRateChanged", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Mediarenditionchanged(const MediaRenditionChangedParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.mediaRenditionChanged", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Mediaended(const MediaEndedParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.mediaEnded", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Event(const EventParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("metrics.event", request.toString());
}

FireboltOperation firebolt::core::metrics::Metrics::Appinfo(AppInfoParamsBuild build)
{
    FireboltObject request;
    build.write(request);
    return m_impl->client->Send("metrics.appInfo", request.toString());
}

IMetrics& GetMetricsHandle(core::FireboltClient& client)
{
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<Metrics>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<Metrics>(client));
        it = newIt;
    }
    return *it->second;
}


} // namespace metrics
} // namespace core
} // namespace firebolt
