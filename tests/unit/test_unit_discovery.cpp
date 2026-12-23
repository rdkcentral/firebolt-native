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

#include "test_helpers.h"

#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Discovery.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace discovery {
namespace test {

TEST(UnitDiscovery, WatchedV2_SendsV2Params) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetDiscoveryV2Handle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    WatchedParamsV2 params;
    params.entityId = "entity-1";
    params.entityType = EntityType::Channel;
    params.progress = 0.5;
    auto op = module.WatchedV2(params);
    op.Get(std::chrono::milliseconds(500));

    auto sent = transport->LastSentMessage();
    EXPECT_NE(sent.find("discovery.watched"), std::string::npos);
    EXPECT_NE(sent.find("entity-1"), std::string::npos);
    EXPECT_NE(sent.find("entityType"), std::string::npos);
    EXPECT_NE(sent.find("channel"), std::string::npos);
}

TEST(UnitDiscovery, Watched_Timeout) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetDiscoveryHandle(client);

    WatchedParams params;
    params.entityId = "entity-2";
    auto op = module.Watched(params);
    EXPECT_TRUE(op.Get(std::chrono::milliseconds(50)).empty());
    EXPECT_NE(transport->LastSentMessage().find("discovery.watched"), std::string::npos);
}

TEST(UnitDiscovery, Watched_Error) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetDiscoveryHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("bad request"));
    WatchedParams params;
    params.entityId = "entity-3";
    bool errorCalled = false;
    auto op = module.Watched(params);
    op.OnError([&](const std::string&) { errorCalled = true; });
    op.Then([](const auto&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled; }));
}

} // namespace test
} // namespace discovery
} // namespace core
} // namespace firebolt
