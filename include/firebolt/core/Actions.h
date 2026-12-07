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
namespace actions {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::FireboltModel;

// Primitive type definition
using FireboltString = std::string;

struct IntentPayload : public FireboltModel<IntentPayload> {
    uint64_t intentId;
    FireboltObject intent;

    void write(FireboltObject& object) const {
        object.set<uint64_t>("intentId", intentId);
        object.setObject("intent", intent);
    }

    void read(const FireboltObject& object) {
        if (object.has("intentId")) {
            intentId = object.get<uint64_t>("intentId");
        }
        if (object.has("intent")) {
            intent = object.getObject("intent");
        }
    }
};

struct StartParams {
    FireboltObject intent;
    std::optional<std::string> handlerAppId;

    void write(FireboltObject& object) const {
        object.setObject("intent", intent);
        if (handlerAppId.has_value()) {
            object.set<std::string>("handlerAppId", handlerAppId.value());
        }
    }

    void read(const FireboltObject& object) {
        if (object.has("intent")) {
            intent = object.getObject("intent");
        }
        if (object.has("handlerAppId")) {
            handlerAppId = object.get<std::string>("handlerAppId");
        }
    }
};


class IActions {
public:
    virtual ~IActions() = default;

    virtual FireboltOperation<IntentPayload> GetIntent() = 0;

    virtual FireboltOperation<void> Start(FireboltObject intent, std::optional<std::string> handlerAppId = std::nullopt) = 0;

    virtual FireboltSubscription OnIntent(std::function<void(const IntentPayload&, bool cancelled)> listener) = 0;

};

class Actions : public IActions {
public:
    explicit Actions(core::FireboltClient& client)
        : m_client(client)
    {
    }

    FireboltOperation<IntentPayload> GetIntent() override
    {
        return m_client.Send<IntentPayload>("actions.intent", FireboltObject{});
    }

    FireboltOperation<void> Start(FireboltObject intent, std::optional<std::string> handlerAppId = std::nullopt) override
    {
        StartParams params;
        params.intent = intent;
        params.handlerAppId = handlerAppId;
        FireboltObject request;
        params.write(request);
        return m_client.Send<void>("actions.start", request);
    }

    FireboltSubscription OnIntent(std::function<void(const IntentPayload&, bool cancelled)> listener) override
    {
        return m_client.Subscribe<IntentPayload>("actions.onIntent", [listener](const IntentPayload& value, bool cancelled) {
            listener(value, cancelled);
        });
    }

private:
    core::FireboltClient& m_client;
};

inline IActions& ActionsInterface(core::FireboltClient& client)
{
    return client.GetInterface<Actions>();
}

} // namespace actions
} // namespace core
} // namespace firebolt
