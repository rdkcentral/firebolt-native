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

#include "firebolt/core/Presentation.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/detail/Payload.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/subscriptions/BoolSubscription.h>

namespace firebolt {
namespace core {
namespace presentation {

using common::FireboltObject;
using common::FireboltOperation;
using common::BoolOperation;
using common::BoolSubscription;

struct Presentation::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::presentation::Presentation::Presentation(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::presentation::Presentation::~Presentation() = default;

BoolOperation firebolt::core::presentation::Presentation::GetFocused()
{
    return BoolOperation(m_impl->client->Send("presentation.focused", "{}"));
}

BoolSubscription firebolt::core::presentation::Presentation::OnFocusedChanged(std::function<void(bool, bool)> listener)
{
    return BoolSubscription(m_impl->client->Subscribe("presentation.onFocusedChanged", [listener](const std::string& message) {
        if (message.empty()) {
            listener(false, true);
            return;
        }
        listener(common::detail::ExtractBoolPayload(message), false);
    }));
}

IPresentation& GetPresentationHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(IPresentation), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<Presentation>(std::make_shared<Presentation>(client));
    });
    return *static_cast<IPresentation*>(instance.get());
}


} // namespace presentation
} // namespace core
} // namespace firebolt
