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
namespace discovery {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class EntityType {
    Channel,  // Linear channel entity
    Program,  // VOD program entity (default)
};

std::string EntityTypeToString(EntityType value);
EntityType EntityTypeFromString(const std::string& str);

struct WatchedParams : public FireboltModel<WatchedParams> {
    std::string entityId;
    std::optional<double> progress;
    std::optional<bool> completed;
    std::optional<std::string> watchedOn;
    std::optional<shared::AgePolicy> agePolicy;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};
struct WatchedParamsV2 : public WatchedParams {
    std::optional<EntityType> entityType;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};


class IDiscovery {
public:
    virtual ~IDiscovery() = default;

    virtual FireboltOperation<void> Watched(const WatchedParams& params) = 0;

};
class IDiscoveryV2 : public IDiscovery {
public:
    virtual ~IDiscoveryV2() = default;

    virtual FireboltOperation<void> WatchedV2(const WatchedParamsV2& params) = 0;

};


class Discovery : public IDiscovery {
public:
    explicit Discovery(core::FireboltClient& client);

    FireboltOperation<void> Watched(const WatchedParams& params) ;

protected:
    core::FireboltClient& m_client;

private:
};
class DiscoveryV2 : public Discovery, virtual public IDiscoveryV2 {
public:
    explicit DiscoveryV2(core::FireboltClient& client);

    FireboltOperation<void> Watched(const WatchedParams& params) override;

    FireboltOperation<void> WatchedV2(const WatchedParamsV2& params);

protected:

private:
};


IDiscovery& GetDiscoveryHandle(core::FireboltClient& client);
IDiscoveryV2& GetDiscoveryV2Handle(core::FireboltClient& client);

} // namespace discovery
} // namespace core
} // namespace firebolt
