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
#include "firebolt/core/Accessibility.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace accessibility {
namespace test {

TEST(UnitAccessibility, GetAudioDescription_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetAccessibilityHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("true"));
    EXPECT_TRUE(module.GetAudiodescription().Get(std::chrono::milliseconds(500)));
    EXPECT_NE(transport->LastSentMessage().find("accessibility.audioDescription"), std::string::npos);
}

TEST(UnitAccessibility, GetHighContrastUI_Error) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetAccessibilityHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("device error"));
    bool errorCalled = false;
    bool successCalled = false;
    auto op = module.GetHighcontrastui();
    op.OnError([&](const std::string& msg) {
        errorCalled = true;
        EXPECT_NE(msg.find("device error"), std::string::npos);
    });
        op.Then([&](bool) { successCalled = true; });
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled; }));
    EXPECT_FALSE(successCalled);
}

TEST(UnitAccessibility, OnAudioDescriptionChanged_EventAndUnsubscribe) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetAccessibilityHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    bool value = false;
    auto sub = module.OnAudioDescriptionChanged([&](bool payload, bool cancelled) {
        received = true;
        value = payload;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("accessibility.onAudioDescriptionChanged", "true");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));
    EXPECT_TRUE(value);

    size_t before = transport->SentCount();
    sub.Unsubscribe();
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > before; }));
}

} // namespace test
} // namespace accessibility
} // namespace core
} // namespace firebolt
