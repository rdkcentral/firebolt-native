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

#include "firebolt/common/subscriptions/BoolSubscription.h"

#include <firebolt/common/detail/Payload.h>

namespace firebolt {
namespace common {

struct BoolSubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}

    static bool parseBool(const std::string& json) {
        auto node = detail::ExtractPayload(json);
        if (node.is_object() && node.contains("value")) {
            return node["value"].get<bool>();
        }
        return node.get<bool>();
    }
};

BoolSubscription::BoolSubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

BoolSubscription::~BoolSubscription() = default;
BoolSubscription::BoolSubscription(BoolSubscription&&) noexcept = default;
BoolSubscription& BoolSubscription::operator=(BoolSubscription&&) noexcept = default;

bool BoolSubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool BoolSubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool BoolSubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void BoolSubscription::OnEvent(std::function<void(bool, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(false, true);
            return;
        }
        callback(Impl::parseBool(message), false);
    });
}

} // namespace common
} // namespace firebolt
