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

#include "firebolt/common/subscriptions/StringArraySubscription.h"

#include <firebolt/common/detail/Payload.h>

namespace firebolt {
namespace common {

struct StringArraySubscription::Impl {
    FireboltSubscription subscription;

    explicit Impl(FireboltSubscription sub) : subscription(std::move(sub)) {}

    static std::vector<std::string> parseStringArray(const std::string& json) {
        auto node = detail::ExtractPayload(json);
        if (node.is_object() && node.contains("value")) {
            return node["value"].get<std::vector<std::string>>();
        }
        return node.get<std::vector<std::string>>();
    }
};

StringArraySubscription::StringArraySubscription(FireboltSubscription subscription)
    : m_impl(std::make_unique<Impl>(std::move(subscription))) {
}

StringArraySubscription::~StringArraySubscription() = default;
StringArraySubscription::StringArraySubscription(StringArraySubscription&&) noexcept = default;
StringArraySubscription& StringArraySubscription::operator=(StringArraySubscription&&) noexcept = default;

bool StringArraySubscription::IsValid() const {
    return m_impl->subscription.IsValid();
}

bool StringArraySubscription::IsActive() const {
    return m_impl->subscription.IsActive();
}

bool StringArraySubscription::Unsubscribe() {
    return m_impl->subscription.Unsubscribe();
}

void StringArraySubscription::OnEvent(std::function<void(const std::vector<std::string>&, bool)> callback) {
    m_impl->subscription.AddEventHandler([callback](const std::string& message) {
        if (message.empty()) {
            callback({}, true);
            return;
        }
        callback(Impl::parseStringArray(message), false);
    });
}

} // namespace common
} // namespace firebolt
