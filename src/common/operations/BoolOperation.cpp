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

#include "firebolt/common/operations/BoolOperation.h"

#include <firebolt/common/detail/Payload.h>

namespace firebolt {
namespace common {

struct BoolOperation::Impl {
    FireboltOperation op;

    explicit Impl(FireboltOperation operation) : op(std::move(operation)) {}

    bool parseBool(const std::string& json) const {
        return detail::ExtractPayloadNode(json).get<bool>();
    }
};

BoolOperation::BoolOperation(FireboltOperation op)
    : m_impl(std::make_shared<Impl>(std::move(op))) {
}

BoolOperation::~BoolOperation() = default;

bool BoolOperation::Get(std::chrono::milliseconds timeout) {
    return detail::GetSyncResult<bool>(m_impl->op, timeout);
}

void BoolOperation::Then(std::function<void(bool)> callback) {
    auto impl = m_impl;
    m_impl->op.Then([callback, impl](const std::string& json) {
        try {
            callback(impl->parseBool(json));
        } catch (const std::exception& e) {
            impl->op.ReportLocalError("Malformed operation response: " + std::string(e.what()));
        }
    });
}

void BoolOperation::OnError(std::function<void(const std::string&)> callback) {
    m_impl->op.OnError(callback);
}

bool BoolOperation::HasError() const {
    return m_impl->op.HasError();
}

std::string BoolOperation::GetError() const {
    return m_impl->op.GetError();
}

} // namespace common
} // namespace firebolt
