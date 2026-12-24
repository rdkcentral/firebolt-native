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
#include <firebolt/common/detail/Payload.h>
#include <firebolt/common/FireboltOperation.h>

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


// MemoryUsageOperation implementation
struct MemoryUsageOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    MemoryUsage parseMemoryUsage(const std::string& json) const {
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        MemoryUsage result{};
        result.read(obj);
        return result;
    }
};

MemoryUsageOperation::MemoryUsageOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

MemoryUsageOperation::~MemoryUsageOperation() = default;

MemoryUsage MemoryUsageOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseMemoryUsage(json);
}

void MemoryUsageOperation::Then(std::function<void(const MemoryUsage&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseMemoryUsage(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void MemoryUsageOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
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

MemoryUsageOperation firebolt::core::stats::Stats::GetMemoryusage()
{
    return MemoryUsageOperation(m_impl->client->Send("stats.memoryUsage", "{}"));
}

IStats& GetStatsHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(IStats), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<Stats>(std::make_shared<Stats>(client));
    });
    return *static_cast<IStats*>(instance.get());
}


} // namespace stats
} // namespace core
} // namespace firebolt
