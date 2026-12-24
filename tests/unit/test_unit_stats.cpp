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
#include "firebolt/core/Stats.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace stats {
namespace test {

TEST(UnitStats, GetMemoryUsage_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetStatsHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({"userMemoryUsed":1024,"userMemoryLimit":2048,"gpuMemoryUsed":512,"gpuMemoryLimit":1024})"));
    auto result = module.GetMemoryusage().Get(std::chrono::milliseconds(500));
    EXPECT_EQ(result.userMemoryUsed, 1024u);
    EXPECT_EQ(result.userMemoryLimit, 2048u);
    EXPECT_EQ(result.gpuMemoryUsed, 512u);
    EXPECT_EQ(result.gpuMemoryLimit, 1024u);
    EXPECT_NE(transport->LastSentMessage().find("stats.memoryUsage"), std::string::npos);
}

TEST(UnitStats, GetMemoryUsage_Error) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetStatsHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("stats unavailable"));
    std::atomic<bool> errorCalled{false};
    auto op = module.GetMemoryusage();
    op.OnError([&](const std::string&) { errorCalled.store(true); });
    op.Then([](const auto&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled.load(); }));
}

} // namespace test
} // namespace stats
} // namespace core
} // namespace firebolt
