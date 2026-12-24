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

TEST(UnitDiscovery, DiscoveryV2_InterfacePointerIsAdjusted) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetDiscoveryV2Handle(client);

    // DiscoveryV2 inherits IDiscoveryV2 virtually, so the interface subobject
    // is not at the complete-object address. Recover the complete object via
    // dynamic_cast and verify the handle points at the adjusted subobject,
    // not the unadjusted complete-object address stored by type erasure.
    auto* viaInterface = &module;
    auto* complete = dynamic_cast<DiscoveryV2*>(viaInterface);
    ASSERT_NE(complete, nullptr);
    EXPECT_EQ(viaInterface, static_cast<IDiscoveryV2*>(complete));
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
    std::atomic<bool> errorCalled{false};
    auto op = module.Watched(params);
    op.OnError([&](const std::string&) { errorCalled.store(true); });
    op.Then([](const auto&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled.load(); }));
}

TEST(UnitDiscovery, Discovery_MoveAssignment) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    FireboltClient client(transport);

    Discovery first(client);
    Discovery second(client);
    second = std::move(first);

    WatchedParams params;
    params.entityId = "entity-move";
    second.Watched(params).Get(std::chrono::milliseconds(500));
    EXPECT_NE(transport->LastSentMessage().find("discovery.watched"), std::string::npos);
}

TEST(UnitDiscovery, DiscoveryV2_MoveAssignment) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    FireboltClient client(transport);

    DiscoveryV2 first(client);
    DiscoveryV2 second(client);
    second = std::move(first);

    WatchedParamsV2 params;
    params.entityId = "entity-move-v2";
    second.WatchedV2(params).Get(std::chrono::milliseconds(500));
    EXPECT_NE(transport->LastSentMessage().find("discovery.watched"), std::string::npos);
}

} // namespace test
} // namespace discovery
} // namespace core
} // namespace firebolt
