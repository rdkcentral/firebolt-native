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

FireboltSubscription::FireboltSubscription(std::shared_ptr<ISubscriptionState> state)
    : m_state(state) {
}

FireboltSubscription::~FireboltSubscription() {
    // Automatically unsubscribe on destruction
    if (m_state) {
        m_state->Unsubscribe();
    }
}

bool FireboltSubscription::IsValid() const {
    return m_state != nullptr;
}

bool FireboltSubscription::IsActive() const {
    return m_state ? m_state->IsActive() : false;
}

bool FireboltSubscription::Unsubscribe() {
    return m_state ? m_state->Unsubscribe() : false;
}

} // namespace common
} // namespace firebolt
