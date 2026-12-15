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

#include "firebolt/core/Discovery.h"

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace core {
namespace discovery {

using common::FireboltObject;

std::string EntityTypeToString(EntityType value) {
    switch (value) {
        case EntityType::Channel: return "channel";
        case EntityType::Program: return "program";
    }
    return "channel";  // default
}

EntityType EntityTypeFromString(const std::string& str) {
    if (str == "channel") return EntityType::Channel;
    if (str == "program") return EntityType::Program;
    return EntityType::Channel;  // default
}

void firebolt::core::discovery::WatchedParams::write(FireboltObject& object) const {
    object.set<std::string>("entityId", entityId);
    if (progress.has_value()) {
        object.set<double>("progress", progress.value());
    }
    if (completed.has_value()) {
        object.set<bool>("completed", completed.value());
    }
    if (watchedOn.has_value()) {
        object.set<std::string>("watchedOn", watchedOn.value());
    }
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::discovery::WatchedParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get<std::string>("entityId");
    }
    if (object.has("progress")) {
        progress = object.get<double>("progress");
    }
    if (object.has("completed")) {
        completed = object.get<bool>("completed");
    }
    if (object.has("watchedOn")) {
        watchedOn = object.get<std::string>("watchedOn");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}
void firebolt::core::discovery::WatchedParamsV2::write(FireboltObject& object) const {
    firebolt::core::discovery::WatchedParams::write(object);
    object.set<std::string>("entityId", entityId);
    if (entityType.has_value()) {
        object.set<std::string>("entityType", EntityTypeToString(entityType.value()));
    }
    if (progress.has_value()) {
        object.set<double>("progress", progress.value());
    }
    if (completed.has_value()) {
        object.set<bool>("completed", completed.value());
    }
    if (watchedOn.has_value()) {
        object.set<std::string>("watchedOn", watchedOn.value());
    }
    if (agePolicy.has_value()) {
        object.set<std::string>("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::discovery::WatchedParamsV2::read(const FireboltObject& object) {
    firebolt::core::discovery::WatchedParams::read(object);
    if (object.has("entityId")) {
        entityId = object.get<std::string>("entityId");
    }
    if (object.has("entityType")) {
        entityType = EntityTypeFromString(object.get<std::string>("entityType"));
    }
    if (object.has("progress")) {
        progress = object.get<double>("progress");
    }
    if (object.has("completed")) {
        completed = object.get<bool>("completed");
    }
    if (object.has("watchedOn")) {
        watchedOn = object.get<std::string>("watchedOn");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}



firebolt::core::discovery::Discovery::Discovery(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<void> firebolt::core::discovery::Discovery::Watched(const WatchedParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("discovery.watched", request);
}

IDiscovery& GetDiscoveryHandle(core::FireboltClient& client)
{
    return static_cast<IDiscovery&>(client.GetInterface<Discovery>());
}


} // namespace discovery
} // namespace core
} // namespace firebolt
