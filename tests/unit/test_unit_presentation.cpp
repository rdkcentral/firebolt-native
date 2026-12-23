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
#include "firebolt/core/Presentation.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace presentation {
namespace test {

TEST(UnitPresentation, GetFocused_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetPresentationHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("true"));
    EXPECT_TRUE(module.GetFocused().Get(std::chrono::milliseconds(500)));
    EXPECT_NE(transport->LastSentMessage().find("presentation.focused"), std::string::npos);
}

TEST(UnitPresentation, GetFocused_Error) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetPresentationHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("no presentation"));
    bool errorCalled = false;
    auto op = module.GetFocused();
    op.OnError([&](const std::string&) { errorCalled = true; });
    op.Then([](const auto&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled; }));
}

TEST(UnitPresentation, OnFocusedChanged_EventAndUnsubscribe) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetPresentationHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    bool value = false;
    auto sub = module.OnFocusedChanged([&](bool payload, bool cancelled) {
        received = true;
        value = payload;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("presentation.onFocusedChanged", "true");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));
    EXPECT_TRUE(value);

    size_t before = transport->SentCount();
    sub.Unsubscribe();
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > before; }));
}

} // namespace test
} // namespace presentation
} // namespace core
} // namespace firebolt
