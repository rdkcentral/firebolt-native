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
#include "firebolt/core/Window.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace window {
namespace test {

TEST(UnitWindow, AddKeyIntercepts_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetWindowHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    auto op = module.Addkeyintercepts({"enter", "back"});
    auto response = op.Get(std::chrono::milliseconds(500));
    EXPECT_NE(response.find("result"), std::string::npos);

    auto sent = transport->LastSentMessage();
    EXPECT_NE(sent.find("window.addKeyIntercepts"), std::string::npos);
    EXPECT_NE(sent.find("enter"), std::string::npos);
}

TEST(UnitWindow, RemoveKeyIntercepts_Timeout) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetWindowHandle(client);

    auto op = module.Removekeyintercepts({"enter"});
    EXPECT_TRUE(op.Get(std::chrono::milliseconds(50)).empty());
    EXPECT_NE(transport->LastSentMessage().find("window.removeKeyIntercepts"), std::string::npos);
}

TEST(UnitWindow, AddKeyIntercepts_Error) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetWindowHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("invalid key"));
    std::atomic<bool> errorCalled{false};
    auto op = module.Addkeyintercepts({"bogus"});
    op.OnError([&](const std::string&) { errorCalled.store(true); });
    op.Then([](const auto&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled.load(); }));
}

} // namespace test
} // namespace window
} // namespace core
} // namespace firebolt
