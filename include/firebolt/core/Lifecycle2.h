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
namespace lifecycle2 {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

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

struct StateChangedEvent : public FireboltModel<StateChangedEvent> {
    LifecycleState oldState;
    LifecycleState newState;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};

struct CloseParams : public FireboltModel<CloseParams> {
    CloseType type;

    void write(FireboltObject& object) const;

    void read(const FireboltObject& object);
};


class ILifecycle2 {
public:
    virtual ~ILifecycle2() = default;

    virtual FireboltOperation<void> Close(CloseType type) = 0;

    virtual FireboltOperation<std::string> State() = 0;

    virtual FireboltSubscription OnStateChanged(std::function<void(const StateChangedEvent&, bool cancelled)> listener) = 0;

};


class Lifecycle2 : public ILifecycle2 {
public:
    explicit Lifecycle2(core::FireboltClient& client);

    FireboltOperation<void> Close(CloseType type) ;

    FireboltOperation<std::string> State() ;

    FireboltSubscription OnStateChanged(std::function<void(const StateChangedEvent&, bool cancelled)> listener) override;

protected:
    core::FireboltClient& m_client;

private:
};


ILifecycle2& GetLifecycle2Handle(core::FireboltClient& client);

} // namespace lifecycle2
} // namespace core
} // namespace firebolt
