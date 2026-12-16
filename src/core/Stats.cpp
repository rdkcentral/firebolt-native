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
#include <firebolt/common/FireboltOperation.h>
#include <mutex>
#include <unordered_map>

namespace firebolt {
namespace core {
namespace stats {

using common::FireboltObject;
using common::FireboltOperation;

void MemoryUsage::write(FireboltObject& object) const {
    object.set("userMemoryUsed", userMemoryUsed);
    object.set("userMemoryLimit", userMemoryLimit);
    object.set("gpuMemoryUsed", gpuMemoryUsed);
    object.set("gpuMemoryLimit", gpuMemoryLimit);
}

void MemoryUsage::read(const FireboltObject& object) {
    if (object.has("userMemoryUsed")) {
        userMemoryUsed = object.getUint64("userMemoryUsed");
    }
    if (object.has("userMemoryLimit")) {
        userMemoryLimit = object.getUint64("userMemoryLimit");
    }
    if (object.has("gpuMemoryUsed")) {
        gpuMemoryUsed = object.getUint64("gpuMemoryUsed");
    }
    if (object.has("gpuMemoryLimit")) {
        gpuMemoryLimit = object.getUint64("gpuMemoryLimit");
    }
}

struct Stats::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::stats::Stats::Stats(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::stats::Stats::~Stats() = default;

FireboltOperation firebolt::core::stats::Stats::GetMemoryusage()
{
    return m_impl->client->Send("stats.memoryUsage", "{}");
}

IStats& GetStatsHandle(core::FireboltClient& client)
{
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<Stats>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<Stats>(client));
        it = newIt;
    }
    return *it->second;
}


} // namespace stats
} // namespace core
} // namespace firebolt
