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
#include <string>
#include <utility>
#include <memory>
#include <chrono>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>

namespace firebolt
{
namespace core
{
namespace lifecycle
{

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;

// Primitive type definition
using FireboltString = std::string;

class LifecycleState
{
public:
    FireboltString state;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};

// Custom operation for LifecycleState
class LifecycleStateOperation {
public:
    explicit LifecycleStateOperation(FireboltOperation op);
    ~LifecycleStateOperation();

    LifecycleStateOperation(const LifecycleStateOperation&) = delete;
    LifecycleStateOperation& operator=(const LifecycleStateOperation&) = delete;

    LifecycleStateOperation(LifecycleStateOperation&&) noexcept = default;
    LifecycleStateOperation& operator=(LifecycleStateOperation&&) noexcept = default;

    LifecycleState Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(const LifecycleState&)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

class ILifecycle
{
public:
    virtual ~ILifecycle() = default;

    virtual LifecycleStateOperation GetLifecycleState() = 0;
    virtual FireboltSubscription OnStateChanged(std::function<void(const LifecycleState&)> listener) = 0;
};

class Lifecycle final : public ILifecycle
{
public:
    explicit Lifecycle(core::FireboltClient& client);
    ~Lifecycle() = default;

    // Disable copy
    Lifecycle(const Lifecycle&) = delete;
    Lifecycle& operator=(const Lifecycle&) = delete;

    // Enable move
    Lifecycle(Lifecycle&&) noexcept = default;
    Lifecycle& operator=(Lifecycle&&) noexcept = default;

    LifecycleStateOperation GetLifecycleState() override;
    FireboltSubscription OnStateChanged(std::function<void(const LifecycleState&)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

inline ILifecycle& LifecycleInterface(core::FireboltClient& client)
{
    // Implementation in Lifecycle.cpp to manage instances
    extern ILifecycle& LifecycleInterfaceImpl(core::FireboltClient& client);
    return LifecycleInterfaceImpl(client);
}

} // namespace lifecycle
} // namespace core
} // namespace firebolt
