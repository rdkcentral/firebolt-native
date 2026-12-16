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

#include <chrono>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <mutex>
#include <unordered_map>

namespace firebolt {
namespace core {
namespace actions {

using common::FireboltObject;
using common::FireboltOperation;
using common::BoolOperation;

void IntentPayload::write(FireboltObject& object) const {
    object.set("intentId", intentId);
    object.setObject("intent", intent);
}

void IntentPayload::read(const FireboltObject& object) {
    if (object.has("intentId")) {
        intentId = object.getUint64("intentId");
    }
    if (object.has("intent")) {
        intent = object.getObject("intent");
    }
}

void firebolt::core::actions::StartParams::write(FireboltObject& object) const {
    object.setObject("intent", intent);
    if (handlerAppId.has_value()) {
        object.set("handlerAppId", handlerAppId.value());
    }
}

void firebolt::core::actions::StartParams::read(const FireboltObject& object) {
    if (object.has("intent")) {
        intent = object.getObject("intent");
    }
    if (object.has("handlerAppId")) {
        handlerAppId = object.get("handlerAppId");
    }
}

// IntentPayloadOperation implementation
struct IntentPayloadOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    IntentPayload parsePayload(const std::string& json) const {
        FireboltObject obj;
        obj.fromString(json);
        IntentPayload payload;
        payload.read(obj);
        return payload;
    }
};

IntentPayloadOperation::IntentPayloadOperation(FireboltOperation op)
    : m_impl(std::make_unique<Impl>(std::move(op))) {}

IntentPayloadOperation::~IntentPayloadOperation() = default;

IntentPayload IntentPayloadOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parsePayload(json);
}

void IntentPayloadOperation::Then(std::function<void(const IntentPayload&)> callback) {
    m_impl->op.Then([callback, this](const std::string& json) {
        IntentPayload payload = m_impl->parsePayload(json);
        callback(payload);
    });
}

void IntentPayloadOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

struct Actions::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::actions::Actions::Actions(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::actions::Actions::~Actions() = default;

IntentPayloadOperation firebolt::core::actions::Actions::GetIntent()
{
    return IntentPayloadOperation(m_impl->client->Send("actions.intent", "{}"));
}

BoolOperation firebolt::core::actions::Actions::Start(const StartParams& params)
{
    FireboltObject request;
    params.write(request);
    return BoolOperation(m_impl->client->Send("actions.start", request.toString()));
}

FireboltSubscription firebolt::core::actions::Actions::OnIntent(std::function<void(const std::string&, bool cancelled)> listener)
{
    return m_impl->client->Subscribe("actions.onIntent", [listener](const std::string& value) {
        listener(value, false);
    });
}

IActions& GetActionsHandle(core::FireboltClient& client)
{
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<Actions>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<Actions>(client));
        it = newIt;
    }
    return *it->second;
}


} // namespace actions
} // namespace core
} // namespace firebolt
