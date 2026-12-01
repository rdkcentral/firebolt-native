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
namespace shared {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

enum class AgePolicy {
    App_adult,  // Adult content classification
    App_child,  // Child content classification
    App_teen,  // Teen content classification
};

inline static std::string AgePolicyToString(AgePolicy value) {
    switch (value) {
        case AgePolicy::App_adult: return "app:adult";
        case AgePolicy::App_child: return "app:child";
        case AgePolicy::App_teen: return "app:teen";
    }
    return "app:adult";  // default
}

inline static AgePolicy AgePolicyFromString(const std::string& str) {
    if (str == "app:adult") return AgePolicy::App_adult;
    if (str == "app:child") return AgePolicy::App_child;
    if (str == "app:teen") return AgePolicy::App_teen;
    return AgePolicy::App_adult;  // default
}


class IShared {
public:
    virtual ~IShared() = default;

};

class Shared : public IShared {
public:
    explicit Shared(core::FireboltClient& client)
        : m_client(client)
    {{
    }}

private:
    core::FireboltClient& m_client;
};

inline IShared& SharedInterface(core::FireboltClient& client)
{
    return client.GetInterface<Shared>();
}

} // namespace shared
} // namespace core
} // namespace firebolt
