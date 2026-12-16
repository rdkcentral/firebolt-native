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

#include "firebolt/core/Lifecycle.h"

#include <firebolt/common/FireboltObject.h>
#include <mutex>
#include <unordered_map>

namespace firebolt
{
namespace core
{
namespace lifecycle
{

using common::FireboltObject;

void LifecycleState::write(FireboltObject& object) const {
    object.set("state", state);
}

void LifecycleState::read(const FireboltObject& object) {
    state = object.get("state");
}

// LifecycleStateOperation implementation
struct LifecycleStateOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    LifecycleState parseLifecycleState(const std::string& json) const {
        LifecycleState result;
        FireboltObject obj;
        obj.fromString(json);
        result.read(obj);
        return result;
    }
};

LifecycleStateOperation::LifecycleStateOperation(FireboltOperation op)
    : m_impl(std::make_unique<Impl>(std::move(op))) {
}

LifecycleStateOperation::~LifecycleStateOperation() = default;

LifecycleState LifecycleStateOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseLifecycleState(json);
}

void LifecycleStateOperation::Then(std::function<void(const LifecycleState&)> callback) {
    m_impl->op.Then([callback, this](const std::string& json) {
        LifecycleState result = m_impl->parseLifecycleState(json);
        callback(result);
    });
}

struct Lifecycle::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

Lifecycle::Lifecycle(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client)) {
}

LifecycleStateOperation Lifecycle::GetLifecycleState() {
    return LifecycleStateOperation(m_impl->client->Send("lifecycle.state", "{}"));
}

FireboltSubscription Lifecycle::OnStateChanged(std::function<void(const LifecycleState&)> listener) {
    return m_impl->client->Subscribe("lifecycle.onStateChanged", [listener](const std::string& responseJson) {
        // Parse JSON string to LifecycleState
        LifecycleState result;
        FireboltObject obj;
        obj.fromString(responseJson);
        result.read(obj);
        listener(result);
    });
}

ILifecycle& LifecycleInterfaceImpl(core::FireboltClient& client) {
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<Lifecycle>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<Lifecycle>(client));
        it = newIt;
    }
    return *it->second;
}

} // namespace lifecycle
} // namespace core
} // namespace firebolt
