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
#include <mutex>
#include <unordered_map>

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
    object.set("entityId", entityId);
    if (progress.has_value()) {
        object.set("progress", progress.value());
    }
    if (completed.has_value()) {
        object.set("completed", completed.value());
    }
    if (watchedOn.has_value()) {
        object.set("watchedOn", watchedOn.value());
    }
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::discovery::WatchedParams::read(const FireboltObject& object) {
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("progress")) {
        progress = object.getDouble("progress");
    }
    if (object.has("completed")) {
        completed = object.getBool("completed");
    }
    if (object.has("watchedOn")) {
        watchedOn = object.get("watchedOn");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}

void firebolt::core::discovery::WatchedParamsV2::write(FireboltObject& object) const {
    firebolt::core::discovery::WatchedParams::write(object);
    object.set("entityId", entityId);
    if (entityType.has_value()) {
        object.set("entityType", EntityTypeToString(entityType.value()));
    }
    if (progress.has_value()) {
        object.set("progress", progress.value());
    }
    if (completed.has_value()) {
        object.set("completed", completed.value());
    }
    if (watchedOn.has_value()) {
        object.set("watchedOn", watchedOn.value());
    }
    if (agePolicy.has_value()) {
        object.set("agePolicy", shared::AgePolicyToString(agePolicy.value()));
    }
}

void firebolt::core::discovery::WatchedParamsV2::read(const FireboltObject& object) {
    firebolt::core::discovery::WatchedParams::read(object);
    if (object.has("entityId")) {
        entityId = object.get("entityId");
    }
    if (object.has("entityType")) {
        entityType = EntityTypeFromString(object.get("entityType"));
    }
    if (object.has("progress")) {
        progress = object.getDouble("progress");
    }
    if (object.has("completed")) {
        completed = object.getBool("completed");
    }
    if (object.has("watchedOn")) {
        watchedOn = object.get("watchedOn");
    }
    if (object.has("agePolicy")) {
        agePolicy = shared::AgePolicyFromString(object.get("agePolicy"));
    }
}

struct Discovery::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::discovery::Discovery::Discovery(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client)) {
}

firebolt::core::discovery::Discovery::~Discovery() = default;

FireboltOperation firebolt::core::discovery::Discovery::Watched(const WatchedParams& params) {
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("discovery.watched", request.toString());
}

IDiscovery& GetDiscoveryHandle(core::FireboltClient& client) {
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<Discovery>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<Discovery>(client));
        it = newIt;
    }
    return *it->second;
}

IDiscoveryV2& GetDiscoveryV2Handle(core::FireboltClient& client) {
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<DiscoveryV2>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<DiscoveryV2>(client));
        it = newIt;
    }
    return *it->second;
}

} // namespace discovery
} // namespace core
} // namespace firebolt
