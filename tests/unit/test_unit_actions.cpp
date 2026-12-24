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
#include "firebolt/core/Actions.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace actions {
namespace test {

TEST(UnitActions, GetIntent_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetActionsHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({"intentId":7,"intent":{"action":"play"}})"));
    auto result = module.GetIntent().Get(std::chrono::milliseconds(500));
    EXPECT_EQ(result.intentId, 7u);
    EXPECT_NE(transport->LastSentMessage().find("actions.intent"), std::string::npos);
}

TEST(UnitActions, OnIntent_EventDelivery) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetActionsHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    firebolt::test::PublishedValue<uint64_t> event;
    auto sub = module.OnIntent([&](const IntentPayload& payload, bool) {
        event.Publish(payload.intentId);
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("actions.onIntent", R"({"intentId":3,"intent":{"action":"play"}})");
    ASSERT_TRUE(event.Wait());
    EXPECT_EQ(event.value, 3u);
}

TEST(UnitActions, Start_Timeout) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetActionsHandle(client);

    StartParams params;
    params.intent.set("action", "play");
    auto op = module.Start(params);
    EXPECT_TRUE(op.Get(std::chrono::milliseconds(50)).empty());
    EXPECT_NE(transport->LastSentMessage().find("actions.start"), std::string::npos);
}

TEST(UnitActions, Start_SerializesStringLiteralAsString) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetActionsHandle(client);

    StartParams params;
    params.intent.set("action", "play");
    auto op = module.Start(params);
    (void)op.Get(std::chrono::milliseconds(50));

    const auto sent = transport->LastSentMessage();
    EXPECT_NE(sent.find(R"("action":"play")"), std::string::npos);
    EXPECT_EQ(sent.find(R"("action":true)"), std::string::npos);
}

} // namespace test
} // namespace actions
} // namespace core
} // namespace firebolt
