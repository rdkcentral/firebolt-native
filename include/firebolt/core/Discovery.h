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
namespace discovery {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class AgePolicy {
    _0,  // No age policy
    _1,  // Age policy 1
    _2,  // Age policy 2
};

static std::string AgePolicyToString(AgePolicy value) {
    switch (value) {
        case AgePolicy::_0: return "0";
        case AgePolicy::_1: return "1";
        case AgePolicy::_2: return "2";
    }
    return "0";  // default
}

static AgePolicy AgePolicyFromString(const std::string& str) {
    if (str == "0") return AgePolicy::_0;
    if (str == "1") return AgePolicy::_1;
    if (str == "2") return AgePolicy::_2;
    return AgePolicy::_0;  // default
}

struct WatchedParams : public FireboltModel<WatchedParams> {
    std::string entityId;
    std::optional<double> progress;
    std::optional<bool> completed;
    std::optional<std::string> watchedOn;
    std::optional<AgePolicy> agePolicy;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};

void WatchedParams::write(FireboltObject& object) const {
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
        object.set<std::string>("agePolicy", AgePolicyToString(agePolicy.value()));
    }
}

void WatchedParams::read(const FireboltObject& object) {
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
        agePolicy = AgePolicyFromString(object.get<std::string>("agePolicy"));
    }
}


class IDiscovery {
public:
    virtual ~IDiscovery() = default;

    virtual FireboltOperation<std::string> Watched(std::string entityId, std::optional<double> progress = std::nullopt, std::optional<bool> completed = std::nullopt, std::optional<std::string> watchedOn = std::nullopt, std::optional<AgePolicy> agePolicy = std::nullopt) = 0;

};

class Discovery : public IDiscovery {
public:
    explicit Discovery(core::FireboltClient& client)
        : m_client(client)
    {{
    }}

    FireboltOperation<std::string> Watched(std::string entityId, std::optional<double> progress = std::nullopt, std::optional<bool> completed = std::nullopt, std::optional<std::string> watchedOn = std::nullopt, std::optional<AgePolicy> agePolicy = std::nullopt) override
    {{
        WatchedParams params;
        params.entityId = entityId;
        params.progress = progress;
        params.completed = completed;
        params.watchedOn = watchedOn;
        params.agePolicy = agePolicy;
        FireboltObject request;
        params.write(request);
        return m_client.Send<std::string>("discovery.watched", request);
    }}

private:
    core::FireboltClient& m_client;
};

inline IDiscovery& DiscoveryInterface(core::FireboltClient& client)
{
    return client.GetInterface<Discovery>();
}

} // namespace discovery
} // namespace core
} // namespace firebolt
