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
#include "firebolt/core/AppSession.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace appsession {
namespace test {

TEST(UnitAppSession, SetAtmosLock_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetAppSessionHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("true"));
    EXPECT_TRUE(module.Setatmoslock(true).Get(std::chrono::milliseconds(500)));
    EXPECT_NE(transport->LastSentMessage().find("appsession.setAtmosLock"), std::string::npos);
}

TEST(UnitAppSession, SetLowLatencyMode_AsyncError) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetAppSessionHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("invalid state"));
    std::atomic<bool> errorCalled{false};
    std::atomic<bool> successCalled{false};
    auto op = module.Setlowlatencymode(false);
    op.OnError([&](const std::string&) { errorCalled.store(true); });
        op.Then([&](bool) { successCalled.store(true); });
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled.load(); }));
    EXPECT_FALSE(successCalled.load());
}

} // namespace test
} // namespace appsession
} // namespace core
} // namespace firebolt
