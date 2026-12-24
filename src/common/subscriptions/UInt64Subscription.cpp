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
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "firebolt/common/subscriptions/UInt64Subscription.h"

#include <firebolt/common/detail/Payload.h>

namespace firebolt {
namespace common {

struct UInt64Subscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}

    static uint64_t parseUInt64(const std::string& json) {
        auto node = detail::ExtractPayload(json);
        if (node.is_object() && node.contains("value")) {
            return node["value"].get<uint64_t>();
        }
        return node.get<uint64_t>();
    }
};

UInt64Subscription::UInt64Subscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

UInt64Subscription::~UInt64Subscription() = default;
UInt64Subscription::UInt64Subscription(UInt64Subscription&&) noexcept = default;
UInt64Subscription& UInt64Subscription::operator=(UInt64Subscription&&) noexcept = default;

bool UInt64Subscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool UInt64Subscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool UInt64Subscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void UInt64Subscription::OnEvent(std::function<void(uint64_t, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback(0, true);
            return;
        }
        callback(Impl::parseUInt64(message), false);
    });
}

} // namespace common
} // namespace firebolt
