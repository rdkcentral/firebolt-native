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
namespace stats {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

struct MemoryUsage : public FireboltModel<MemoryUsage> {
    uint64_t userMemoryUsed;
    uint64_t userMemoryLimit;
    uint64_t gpuMemoryUsed;
    uint64_t gpuMemoryLimit;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("userMemoryUsed", userMemoryUsed);
        object.set<uint64_t>("userMemoryLimit", userMemoryLimit);
        object.set<uint64_t>("gpuMemoryUsed", gpuMemoryUsed);
        object.set<uint64_t>("gpuMemoryLimit", gpuMemoryLimit);
    }

    void read(const FireboltObject& object) {
        if (object.has("userMemoryUsed")) {
            userMemoryUsed = object.get<uint64_t>("userMemoryUsed");
        }
        if (object.has("userMemoryLimit")) {
            userMemoryLimit = object.get<uint64_t>("userMemoryLimit");
        }
        if (object.has("gpuMemoryUsed")) {
            gpuMemoryUsed = object.get<uint64_t>("gpuMemoryUsed");
        }
        if (object.has("gpuMemoryLimit")) {
            gpuMemoryLimit = object.get<uint64_t>("gpuMemoryLimit");
        }
    }
};


class IStats {
public:
    virtual ~IStats() = default;

    virtual FireboltOperation<MemoryUsage> GetMemoryusage() = 0;

};

class Stats : public IStats {
public:
    explicit Stats(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<MemoryUsage> GetMemoryusage() override
    {
        return m_client.Send<MemoryUsage>("stats.memoryUsage", FireboltObject{});
    }

private:
    core::FireboltClient& m_client;
};

inline IStats& StatsInterface(core::FireboltClient& client)
{
    return client.GetInterface<Stats>();
}

} // namespace stats
} // namespace core
} // namespace firebolt
