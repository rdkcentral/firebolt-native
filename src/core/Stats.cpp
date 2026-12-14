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

#include "firebolt/core/Stats.h"

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace core {
namespace stats {

using common::FireboltObject;

void MemoryUsage::write(FireboltObject& object) const {
    object.set<uint64_t>("userMemoryUsed", userMemoryUsed);
    object.set<uint64_t>("userMemoryLimit", userMemoryLimit);
    object.set<uint64_t>("gpuMemoryUsed", gpuMemoryUsed);
    object.set<uint64_t>("gpuMemoryLimit", gpuMemoryLimit);
}

void MemoryUsage::read(const FireboltObject& object) {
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




firebolt::core::stats::Stats::Stats(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<MemoryUsage> firebolt::core::stats::Stats::GetMemoryusage()
{
    return m_client.Send<MemoryUsage>("stats.memoryUsage", FireboltObject{});
}

IStats& GetStatsHandle(core::FireboltClient& client)
{
    return static_cast<IStats&>(client.GetInterface<Stats>());
}


} // namespace stats
} // namespace core
} // namespace firebolt
