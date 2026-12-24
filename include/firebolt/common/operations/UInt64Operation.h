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

#pragma once

#include <memory>
#include <functional>
#include <chrono>
#include <string>

#include <firebolt/common/FireboltOperation.h>

namespace firebolt {
namespace common {

class UInt64Operation {
public:
    explicit UInt64Operation(FireboltOperation op);
    ~UInt64Operation();

    UInt64Operation(const UInt64Operation&) = delete;
    UInt64Operation& operator=(const UInt64Operation&) = delete;

    UInt64Operation(UInt64Operation&&) noexcept = default;
    UInt64Operation& operator=(UInt64Operation&&) noexcept = default;

    uint64_t Get(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000));
    void Then(std::function<void(uint64_t)> callback);
    void OnError(std::function<void(const std::string&)> callback);

    bool HasError() const;
    std::string GetError() const;

private:
    struct Impl;
    std::shared_ptr<Impl> m_impl;
};

} // namespace common
} // namespace firebolt
