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

#include "firebolt/core/Discovery.h"

#include <firebolt/common/FireboltObject.h>
#include <firebolt/common/operations/BoolOperation.h>

namespace firebolt {
namespace core {
namespace discovery {

using common::FireboltObject;
using common::BoolOperation;

struct firebolt::core::discovery::DiscoveryV2::Impl {
    core::FireboltClient* client;
    explicit Impl(core::FireboltClient* c) : client(c) {}
};

firebolt::core::discovery::DiscoveryV2::DiscoveryV2(core::FireboltClient& client)
    : Discovery(client), m_impl(std::make_unique<Impl>(&client))
{
}

firebolt::core::discovery::DiscoveryV2::~DiscoveryV2() = default;

DiscoveryV2::DiscoveryV2(DiscoveryV2&&) noexcept = default;
DiscoveryV2& DiscoveryV2::operator=(DiscoveryV2&&) noexcept = default;

FireboltOperation firebolt::core::discovery::DiscoveryV2::Watched(const WatchedParams& params)
{
    return Discovery::Watched(params);
}

FireboltOperation firebolt::core::discovery::DiscoveryV2::WatchedV2(const WatchedParamsV2& params)
{
    FireboltObject request;
    params.write(request);
    return m_impl->client->Send("discovery.watched", request.toString());
}


} // namespace discovery
} // namespace core
} // namespace firebolt
