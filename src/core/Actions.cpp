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

#include "firebolt/core/Actions.h"

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace core {
namespace actions {

using common::FireboltObject;

void IntentPayload::write(FireboltObject& object) const {
    object.set<uint64_t>("intentId", intentId);
    object.setObject("intent", intent);
}

void IntentPayload::read(const FireboltObject& object) {
    if (object.has("intentId")) {
        intentId = object.get<uint64_t>("intentId");
    }
    if (object.has("intent")) {
        intent = object.getObject("intent");
    }
}

void firebolt::core::actions::StartParams::write(FireboltObject& object) const {
    object.setObject("intent", intent);
    if (handlerAppId.has_value()) {
        object.set<std::string>("handlerAppId", handlerAppId.value());
    }
}

void firebolt::core::actions::StartParams::read(const FireboltObject& object) {
    if (object.has("intent")) {
        intent = object.getObject("intent");
    }
    if (object.has("handlerAppId")) {
        handlerAppId = object.get<std::string>("handlerAppId");
    }
}



firebolt::core::actions::Actions::Actions(core::FireboltClient& client)
    : m_client(client)
{
}

FireboltOperation<IntentPayload> firebolt::core::actions::Actions::GetIntent()
{
    return m_client.Send<IntentPayload>("actions.intent", FireboltObject{});
}

FireboltOperation<void> firebolt::core::actions::Actions::Start(const StartParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_client.Send<void>("actions.start", request);
}

FireboltSubscription firebolt::core::actions::Actions::OnIntent(std::function<void(const IntentPayload&, bool cancelled)> listener)
{
    return m_client.Subscribe<IntentPayload>("actions.onIntent", [listener](const IntentPayload& value, bool cancelled) {
        listener(value, cancelled);
    });
}

IActions& GetActionsHandle(core::FireboltClient& client)
{
    return static_cast<IActions&>(client.GetInterface<Actions>());
}


} // namespace actions
} // namespace core
} // namespace firebolt
