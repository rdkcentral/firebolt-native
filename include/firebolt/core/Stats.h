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

#include <chrono>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>

namespace firebolt {
namespace core {
namespace stats {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;

// Primitive type definition
using FireboltString = std::string;

struct MemoryUsage {
    uint64_t userMemoryUsed;
    uint64_t userMemoryLimit;
    uint64_t gpuMemoryUsed;
    uint64_t gpuMemoryLimit;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};



// Custom operation for MemoryUsage
class MemoryUsageOperation {
public:
    explicit MemoryUsageOperation(FireboltOperation op);
    ~MemoryUsageOperation();

    MemoryUsageOperation(const MemoryUsageOperation&) = delete;
    MemoryUsageOperation& operator=(const MemoryUsageOperation&) = delete;

    MemoryUsageOperation(MemoryUsageOperation&&) noexcept = default;
    MemoryUsageOperation& operator=(MemoryUsageOperation&&) noexcept = default;

    MemoryUsage Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const MemoryUsage&)> callback);
    void OnError(std::function<void(const std::string&)> callback);

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

class IStats {
public:
    virtual ~IStats() = default;

    virtual MemoryUsageOperation GetMemoryusage() = 0;

};


class Stats : public IStats {
public:
    explicit Stats(core::FireboltClient& client);

    ~Stats();

    MemoryUsageOperation GetMemoryusage() override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


IStats& GetStatsHandle(core::FireboltClient& client);

} // namespace stats
} // namespace core
} // namespace firebolt
