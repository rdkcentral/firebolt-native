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

#include "firebolt/extension/larboard/Larboard.h"

#include <firebolt/common/FireboltObject.h>

namespace firebolt {
namespace extension {
namespace larboard {

using common::FireboltObject;
using common::StringOperation;

struct Larboard::Impl {
    core::FireboltClient* client;

    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::extension::larboard::Larboard::Larboard(core::FireboltClient& client)
    : m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::extension::larboard::Larboard::~Larboard() = default;

StringOperation firebolt::extension::larboard::Larboard::Certscope()
{
    return StringOperation(m_impl->client->Send("larboard.certScope", "{}"));
}


ILarboard& GetLarboardHandle(core::FireboltClient& client)
{
    auto instance = client.GetInterface(typeid(ILarboard), [&client]() -> std::shared_ptr<void> {
        return std::shared_ptr<Larboard>(std::make_shared<Larboard>(client));
    });
    return *static_cast<ILarboard*>(instance.get());
}

} // namespace larboard
} // namespace extension
} // namespace firebolt
