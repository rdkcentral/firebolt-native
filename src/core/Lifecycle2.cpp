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

#include "firebolt/core/Lifecycle2.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/detail/Payload.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/StringOperation.h>

namespace firebolt {
namespace core {
namespace lifecycle2 {

using common::FireboltObject;
using common::FireboltOperation;
using common::BoolOperation;
using common::StringOperation;

std::string LifecycleStateToString(LifecycleState value) {
    switch (value) {
        case LifecycleState::Initializing: return "initializing";
        case LifecycleState::Paused: return "paused";
        case LifecycleState::Active: return "active";
        case LifecycleState::Suspended: return "suspended";
        case LifecycleState::Hibernated: return "hibernated";
        case LifecycleState::Terminating: return "terminating";
    }
    return "initializing";  // default
}

LifecycleState LifecycleStateFromString(const std::string& str) {
    if (str == "initializing") return LifecycleState::Initializing;
    if (str == "paused") return LifecycleState::Paused;
    if (str == "active") return LifecycleState::Active;
    if (str == "suspended") return LifecycleState::Suspended;
    if (str == "hibernated") return LifecycleState::Hibernated;
    if (str == "terminating") return LifecycleState::Terminating;
    return LifecycleState::Initializing;  // default
}

std::string CloseTypeToString(CloseType value) {
    switch (value) {
        case CloseType::Deactivate: return "deactivate";
        case CloseType::Unload: return "unload";
        case CloseType::KillReload: return "killReload";
        case CloseType::KillReactivate: return "killReactivate";
    }
    return "deactivate";  // default
}

CloseType CloseTypeFromString(const std::string& str) {
    if (str == "deactivate") return CloseType::Deactivate;
    if (str == "unload") return CloseType::Unload;
    if (str == "killReload") return CloseType::KillReload;
    if (str == "killReactivate") return CloseType::KillReactivate;
    return CloseType::Deactivate;  // default
}

void StateChangedEvent::write(FireboltObject& object) const {
    object.set("oldState", LifecycleStateToString(oldState));
    object.set("newState", LifecycleStateToString(newState));
}

void StateChangedEvent::read(const FireboltObject& object) {
    if (object.has("oldState")) {
        oldState = LifecycleStateFromString(object.get("oldState"));
    }
    if (object.has("newState")) {
        newState = LifecycleStateFromString(object.get("newState"));
    }
}

void firebolt::core::lifecycle2::CloseParams::write(FireboltObject& object) const {
    object.set("type", CloseTypeToString(type));
}

void firebolt::core::lifecycle2::CloseParams::read(const FireboltObject& object) {
    if (object.has("type")) {
        type = CloseTypeFromString(object.get("type"));
    }
}


// StateChangedEventSubscription implementation
struct StateChangedEventSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}
};

StateChangedEventSubscription::StateChangedEventSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

StateChangedEventSubscription::~StateChangedEventSubscription() = default;

StateChangedEventSubscription::StateChangedEventSubscription(StateChangedEventSubscription&&) noexcept = default;
StateChangedEventSubscription& StateChangedEventSubscription::operator=(StateChangedEventSubscription&&) noexcept = default;

bool StateChangedEventSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool StateChangedEventSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool StateChangedEventSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void StateChangedEventSubscription::OnEvent(std::function<void(const StateChangedEvent&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(StateChangedEvent{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        StateChangedEvent event{};
        event.read(obj);
        callback(event, false);
    });
}

struct Lifecycle2::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::lifecycle2::Lifecycle2::Lifecycle2(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::lifecycle2::Lifecycle2::~Lifecycle2() = default;

BoolOperation firebolt::core::lifecycle2::Lifecycle2::Close(CloseType type)
{
    FireboltObject request;
    request.set("type", CloseTypeToString(type));
    return BoolOperation(m_impl->client->Send("lifecycle2.close", request.toString()));
}

StringOperation firebolt::core::lifecycle2::Lifecycle2::State()
{
    return StringOperation(m_impl->client->Send("lifecycle2.state", "{}"));
}

StateChangedEventSubscription firebolt::core::lifecycle2::Lifecycle2::OnStateChanged(std::function<void(const StateChangedEvent&, bool)> listener)
{
    return StateChangedEventSubscription(m_impl->client->Subscribe("lifecycle2.onStateChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(StateChangedEvent{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        StateChangedEvent event{};
        event.read(obj);
        listener(event, false);
    }));
}

ILifecycle2& GetLifecycle2Handle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(ILifecycle2), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<Lifecycle2>(std::make_shared<Lifecycle2>(client));
    });
    return *static_cast<ILifecycle2*>(instance.get());
}


} // namespace lifecycle2
} // namespace core
} // namespace firebolt
