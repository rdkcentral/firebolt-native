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
#include "firebolt/core/Lifecycle2.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace lifecycle2 {
namespace test {

TEST(UnitLifecycle2, State_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetLifecycle2Handle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"("active")"));
    EXPECT_EQ(module.State().Get(std::chrono::milliseconds(500)), "active");
    EXPECT_NE(transport->LastSentMessage().find("lifecycle2.state"), std::string::npos);
}

TEST(UnitLifecycle2, OnStateChanged_EventDelivery) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetLifecycle2Handle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    auto sub = module.OnStateChanged([&](const StateChangedEvent& payload, bool cancelled) {
        received = true;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("lifecycle2.onStateChanged", R"({"oldState":"active","newState":"inactive"})");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));

    size_t before = transport->SentCount();
    sub.Unsubscribe();
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > before; }));
}

TEST(UnitLifecycle2, Close_Error) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetLifecycle2Handle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("cannot close"));
    bool errorCalled = false;
    auto op = module.Close(CloseType::Deactivate);
    op.OnError([&](const std::string&) { errorCalled = true; });
    op.Then([](const auto&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled; }));
}

} // namespace test
} // namespace lifecycle2
} // namespace core
} // namespace firebolt
