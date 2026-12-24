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

#include "firebolt/common/FireboltSubscription.h"

namespace firebolt {
namespace common {

struct FireboltSubscription::Impl {
    std::shared_ptr<ISubscriptionState> state;

    explicit Impl(std::shared_ptr<ISubscriptionState> s) : state(std::move(s)) {}
};

FireboltSubscription::FireboltSubscription(std::shared_ptr<ISubscriptionState> state)
    : m_impl(std::make_unique<Impl>(std::move(state))) {
}

FireboltSubscription::FireboltSubscription(FireboltSubscription&&) noexcept = default;
FireboltSubscription& FireboltSubscription::operator=(FireboltSubscription&&) noexcept = default;

FireboltSubscription::~FireboltSubscription() {
    // Automatically unsubscribe on destruction
    if (m_impl && m_impl->state) {
        m_impl->state->Unsubscribe();
    }
}

bool FireboltSubscription::IsValid() const {
    return m_impl && m_impl->state != nullptr;
}

bool FireboltSubscription::IsActive() const {
    return m_impl && m_impl->state ? m_impl->state->IsActive() : false;
}

bool FireboltSubscription::Unsubscribe() {
    return m_impl && m_impl->state ? m_impl->state->Unsubscribe() : false;
}

void FireboltSubscription::AddEventHandler(std::function<void(const std::string&)> handler) {
    if (m_impl && m_impl->state) {
        m_impl->state->AddEventHandler(std::move(handler));
    }
}

} // namespace common
} // namespace firebolt
