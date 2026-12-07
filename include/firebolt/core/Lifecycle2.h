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

enum class CloseType {
    Deactivate,  // App is deactivated (if active)
    Unload,  // App is deactivated (if active) and terminated
    KillReload,  // App is killed, then reloaded to paused or suspended
    KillReactivate,  // App is killed, reloaded, then activated
};

inline static std::string LifecycleStateToString(LifecycleState value) {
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

inline static LifecycleState LifecycleStateFromString(const std::string& str) {
    if (str == "initializing") return LifecycleState::Initializing;
    if (str == "paused") return LifecycleState::Paused;
    if (str == "active") return LifecycleState::Active;
    if (str == "suspended") return LifecycleState::Suspended;
    if (str == "hibernated") return LifecycleState::Hibernated;
    if (str == "terminating") return LifecycleState::Terminating;
    return LifecycleState::Initializing;  // default
}

inline static std::string CloseTypeToString(CloseType value) {
    switch (value) {
        case CloseType::Deactivate: return "deactivate";
        case CloseType::Unload: return "unload";
        case CloseType::KillReload: return "killReload";
        case CloseType::KillReactivate: return "killReactivate";
    }
    return "deactivate";  // default
}

inline static CloseType CloseTypeFromString(const std::string& str) {
    if (str == "deactivate") return CloseType::Deactivate;
    if (str == "unload") return CloseType::Unload;
    if (str == "killReload") return CloseType::KillReload;
    if (str == "killReactivate") return CloseType::KillReactivate;
    return CloseType::Deactivate;  // default
}

struct StateChangedEvent : public FireboltModel<StateChangedEvent> {
    LifecycleState oldState;
    LifecycleState newState;

    void write(FireboltObject& object) const {
        object.set<std::string>("oldState", LifecycleStateToString(oldState));
        object.set<std::string>("newState", LifecycleStateToString(newState));
    }

    void read(const FireboltObject& object) {
        if (object.has("oldState")) {
            oldState = LifecycleStateFromString(object.get<std::string>("oldState"));
        }
        if (object.has("newState")) {
            newState = LifecycleStateFromString(object.get<std::string>("newState"));
        }
    }
};

struct CloseParams {
    CloseType type;

    void write(FireboltObject& object) const {
        object.set<std::string>("type", CloseTypeToString(type));
    }

    void read(const FireboltObject& object) {
        if (object.has("type")) {
            type = CloseTypeFromString(object.get<std::string>("type"));
        }
    }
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
    explicit Lifecycle2(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<void> Close(CloseType type) override
    {
        CloseParams params;
        params.type = type;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("lifecycle2.close", request);
    }

    FireboltOperation<std::string> State() override
    {
        return m_client.Send<std::string>("lifecycle2.state", FireboltObject{});
    }

    FireboltSubscription OnStateChanged(std::function<void(const StateChangedEvent&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<StateChangedEvent>("lifecycle2.onStateChanged", [listener](const StateChangedEvent& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

private:
    core::FireboltClient& m_client;
};

inline ILifecycle2& Lifecycle2Interface(core::FireboltClient& client)
{
    return client.GetInterface<Lifecycle2>();
}

} // namespace lifecycle2
} // namespace core
} // namespace firebolt
