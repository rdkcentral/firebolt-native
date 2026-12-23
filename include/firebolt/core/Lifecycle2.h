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
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/operations/StringOperation.h>

namespace firebolt {
namespace core {
namespace lifecycle2 {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::BoolOperation;
using common::StringOperation;

// Primitive type definition
using FireboltString = std::string;

enum class LifecycleState {
    Initializing,  // App is starting up; first observable state
    Paused,  // Foreground but not interactive
    Active,  // Foreground and interactive
    Suspended,  // Background
    Hibernated,  // Deep background with reduced resources
    Terminating,  // Being shut down; terminal state
};

std::string LifecycleStateToString(LifecycleState value);
LifecycleState LifecycleStateFromString(const std::string& str);

enum class CloseType {
    Deactivate,  // App is deactivated (if active)
    Unload,  // App is deactivated (if active) and terminated
    KillReload,  // App is killed, then reloaded to paused or suspended
    KillReactivate,  // App is killed, reloaded, then activated
};

std::string CloseTypeToString(CloseType value);
CloseType CloseTypeFromString(const std::string& str);

struct StateChangedEvent {
    LifecycleState oldState;
    LifecycleState newState;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};

struct CloseParams {
    CloseType type;

    void write(FireboltObject& object) const;
    void read(const FireboltObject& object);
};



// Typed subscription wrapper for state change events
class StateChangedEventSubscription {
public:
    explicit StateChangedEventSubscription(FireboltSubscription subscription);
    ~StateChangedEventSubscription();

    StateChangedEventSubscription(const StateChangedEventSubscription&) = delete;
    StateChangedEventSubscription& operator=(const StateChangedEventSubscription&) = delete;

    StateChangedEventSubscription(StateChangedEventSubscription&&) noexcept = default;
    StateChangedEventSubscription& operator=(StateChangedEventSubscription&&) noexcept = default;

    bool IsValid() const;
    bool IsActive() const;
    bool Unsubscribe();
    void OnEvent(std::function<void(const StateChangedEvent&, bool)> callback);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

class ILifecycle2 {
public:
    virtual ~ILifecycle2() = default;

    virtual BoolOperation Close(CloseType type) = 0;

    virtual StringOperation State() = 0;

    virtual StateChangedEventSubscription OnStateChanged(std::function<void(const StateChangedEvent&, bool)> listener) = 0;

};


class Lifecycle2 : public ILifecycle2 {
public:
    explicit Lifecycle2(core::FireboltClient& client);

    ~Lifecycle2();

    BoolOperation Close(CloseType type);

    StringOperation State();

    StateChangedEventSubscription OnStateChanged(std::function<void(const StateChangedEvent&, bool)> listener) override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


ILifecycle2& GetLifecycle2Handle(core::FireboltClient& client);

} // namespace lifecycle2
} // namespace core
} // namespace firebolt
