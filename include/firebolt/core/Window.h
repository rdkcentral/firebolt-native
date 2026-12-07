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
namespace window {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;


struct AddKeyInterceptsParams {
    std::vector<std::string> keys;

    void write(FireboltObject& object) const {
        object.set<std::vector<std::string>>("keys", keys);
    }

    void read(const FireboltObject& object) {
        if (object.has("keys")) {
            keys = object.get<std::vector<std::string>>("keys");
        }
    }
};
struct RemoveKeyInterceptsParams {
    std::vector<std::string> keys;

    void write(FireboltObject& object) const {
        object.set<std::vector<std::string>>("keys", keys);
    }

    void read(const FireboltObject& object) {
        if (object.has("keys")) {
            keys = object.get<std::vector<std::string>>("keys");
        }
    }
};


class IWindow {
public:
    virtual ~IWindow() = default;

    virtual FireboltOperation<void> Addkeyintercepts(std::vector<std::string> keys) = 0;

    virtual FireboltOperation<void> Removekeyintercepts(std::vector<std::string> keys) = 0;

};

class Window : public IWindow {
public:
    explicit Window(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<void> Addkeyintercepts(std::vector<std::string> keys) override
    {
        AddKeyInterceptsParams params;
        params.keys = keys;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("window.addKeyIntercepts", request);
    }

    FireboltOperation<void> Removekeyintercepts(std::vector<std::string> keys) override
    {
        RemoveKeyInterceptsParams params;
        params.keys = keys;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("window.removeKeyIntercepts", request);
    }

private:
    core::FireboltClient& m_client;
};

inline IWindow& WindowInterface(core::FireboltClient& client)
{
    return client.GetInterface<Window>();
}

} // namespace window
} // namespace core
} // namespace firebolt
