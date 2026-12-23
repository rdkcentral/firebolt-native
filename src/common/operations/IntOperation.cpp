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

#include "firebolt/common/operations/IntOperation.h"

#include <firebolt/common/detail/Payload.h>

namespace firebolt {
namespace common {

struct IntOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    int32_t parseInt(const std::string& json) const {
        auto node = detail::ExtractPayload(json);
        if (node.is_object() && node.contains("value")) {
            return node["value"].get<int32_t>();
        }
        return node.get<int32_t>();
    }
};

IntOperation::IntOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

IntOperation::~IntOperation() = default;

int32_t IntOperation::Get(std::chrono::milliseconds timeout) {
    std::string json = m_impl->op.Get(timeout);
    return m_impl->parseInt(json);
}

void IntOperation::Then(std::function<void(int32_t)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        int32_t value = impl->parseInt(json);
        callback(value);
    });
}

void IntOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

} // namespace common
} // namespace firebolt
