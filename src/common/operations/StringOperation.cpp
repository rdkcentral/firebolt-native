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

#include "firebolt/common/operations/StringOperation.h"

#include <firebolt/common/detail/Payload.h>

namespace firebolt {
namespace common {

struct StringOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    std::string parseString(const std::string& json) const {
        return detail::ExtractPayloadNode(json).get<std::string>();
    }
};

StringOperation::StringOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

StringOperation::~StringOperation() = default;

std::string StringOperation::Get(std::chrono::milliseconds timeout) {
    return detail::GetSyncResult<std::string>(m_impl->op, timeout);
}

void StringOperation::Then(std::function<void(const std::string&)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseString(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void StringOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

bool StringOperation::HasError() const {
    return m_impl->op.HasError();
}

std::string StringOperation::GetError() const {
    return m_impl->op.GetError();
}

} // namespace common
} // namespace firebolt
