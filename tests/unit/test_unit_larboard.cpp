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

#include "firebolt/extension/larboard/Larboard.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace extension {
namespace larboard {
namespace test {

TEST(UnitLarboard, Certscope_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& module = GetLarboardHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"("cert-scope-value")"));
    EXPECT_EQ(module.Certscope().Get(std::chrono::milliseconds(500)), "cert-scope-value");
    EXPECT_NE(transport->LastSentMessage().find("larboard.certScope"), std::string::npos);
}

TEST(UnitLarboard, Certscope_Error) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& module = GetLarboardHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("larboard unavailable"));
    std::atomic<bool> errorCalled{false};
    auto op = module.Certscope();
    op.OnError([&](const std::string&) { errorCalled.store(true); });
    op.Then([](const std::string&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled.load(); }));
}

TEST(UnitLarboard, GetLarboardHandle_SameInstancePerClient) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    core::FireboltClient client(transport);
    auto& first = GetLarboardHandle(client);
    auto& second = GetLarboardHandle(client);
    EXPECT_EQ(&first, &second);
}

} // namespace test
} // namespace larboard
} // namespace extension
} // namespace firebolt
