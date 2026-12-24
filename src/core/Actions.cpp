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
#include <firebolt/common/detail/Payload.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>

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
        auto node = common::detail::ExtractPayload(json);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        IntentPayload payload{};
        payload.read(obj);
        return payload;
    }
};

IntentPayloadOperation::IntentPayloadOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {}

IntentPayloadOperation::~IntentPayloadOperation() = default;

IntentPayload IntentPayloadOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parsePayload(json);
}

void IntentPayloadOperation::Then(std::function<void(const IntentPayload&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parsePayload(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void IntentPayloadOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}


// IntentPayloadSubscription implementation
struct IntentPayloadSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}
};

IntentPayloadSubscription::IntentPayloadSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

IntentPayloadSubscription::~IntentPayloadSubscription() = default;

IntentPayloadSubscription::IntentPayloadSubscription(IntentPayloadSubscription&&) noexcept = default;
IntentPayloadSubscription& IntentPayloadSubscription::operator=(IntentPayloadSubscription&&) noexcept = default;

bool IntentPayloadSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool IntentPayloadSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool IntentPayloadSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void IntentPayloadSubscription::OnEvent(std::function<void(const IntentPayload&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(IntentPayload{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        IntentPayload payload{};
        payload.read(obj);
        callback(payload, false);
    });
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

FireboltOperation firebolt::core::actions::Actions::Start(const StartParams& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("actions.start", request.toString());
}

IntentPayloadSubscription firebolt::core::actions::Actions::OnIntent(std::function<void(const IntentPayload&, bool)> listener)
{
    return IntentPayloadSubscription(m_impl->client->Subscribe("actions.onIntent", [listener](const std::string& message) {
        if (message.empty()) {
            listener(IntentPayload{}, true);
            return;
        }
        auto node = common::detail::ExtractPayload(message);
        FireboltObject obj;
        obj.fromString(node.is_discarded() ? "{}" : node.dump());
        IntentPayload payload{};
        payload.read(obj);
        listener(payload, false);
    }));
}

IActions& GetActionsHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(IActions), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<Actions>(std::make_shared<Actions>(client));
    });
    return *static_cast<IActions*>(instance.get());
}


} // namespace actions
} // namespace core
} // namespace firebolt
