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
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/operations/BoolOperation.h>
#include <firebolt/common/subscriptions/BoolSubscription.h>
#include <mutex>
#include <unordered_map>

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
    return BoolSubscription(m_impl->client->Subscribe("presentation.onFocusedChanged", [listener](const std::string& value) {
        // Note: The callback would need to parse the JSON string to bool
        // For now, this is a placeholder - the actual parsing would happen through
        // the BoolSubscription wrapper
        listener(false, false);
    }));
}

IPresentation& GetPresentationHandle(core::FireboltClient& client)
{
    // Module manages its own instances, keyed by client pointer
    static std::unordered_map<FireboltClient*, std::unique_ptr<Presentation>> instances;
    static std::mutex mutex;
    
    std::lock_guard<std::mutex> lock(mutex);
    auto it = instances.find(&client);
    if (it == instances.end()) {
        auto [newIt, _] = instances.emplace(&client, std::make_unique<Presentation>(client));
        it = newIt;
    }
    return *it->second;
}


} // namespace presentation
} // namespace core
} // namespace firebolt
