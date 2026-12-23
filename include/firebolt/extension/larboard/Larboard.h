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

#include <chrono>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <firebolt/core/FireboltClient.h>
#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/FireboltOperation.h>
#include <firebolt/common/FireboltSubscription.h>
#include <firebolt/common/operations/StringOperation.h>

namespace firebolt {
namespace extension {
namespace larboard {

using common::FireboltObject;
using common::FireboltOperation;
using common::FireboltSubscription;
using common::StringOperation;

// Primitive type definition
using FireboltString = std::string;

class ILarboard {
public:
    virtual ~ILarboard() = default;

    virtual StringOperation Certscope() = 0;

};


class Larboard : public ILarboard {
public:
    explicit Larboard(core::FireboltClient& client);

    ~Larboard();

    StringOperation Certscope() override;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};


ILarboard& GetLarboardHandle(core::FireboltClient& client);

} // namespace larboard
} // namespace extension
} // namespace firebolt
