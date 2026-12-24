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
#include "firebolt/core/Metrics.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace metrics {
namespace test {

TEST(UnitMetrics, Ready_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetMetricsHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    auto response = module.Ready().Get(std::chrono::milliseconds(500));
    EXPECT_NE(response.find("result"), std::string::npos);
    EXPECT_NE(transport->LastSentMessage().find("metrics.ready"), std::string::npos);
}

TEST(UnitMetrics, Signin_AsyncError) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetMetricsHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("auth failed"));
    std::atomic<bool> errorCalled{false};
    std::atomic<bool> successCalled{false};
    auto op = module.Signin();
    op.OnError([&](const std::string&) { errorCalled.store(true); });
        op.Then([&](const std::string&) { successCalled.store(true); });
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled.load(); }));
    EXPECT_FALSE(successCalled.load());
}

TEST(UnitMetrics, Appinfo_SendsFlatBuildParam) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetMetricsHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    AppInfoParamsBuild params;
    params.build = "abc123";
    module.Appinfo(params).Get(std::chrono::milliseconds(500));

    // The gateway contract is a flat string param: {"build":"abc123"}, not
    // a nested object wrapper.
    auto sent = nlohmann::json::parse(transport->LastSentMessage());
    EXPECT_EQ(sent["method"], "metrics.appInfo");
    EXPECT_EQ(sent["params"]["build"], "abc123");
    EXPECT_TRUE(sent["params"]["build"].is_string());
}

TEST(UnitMetrics, Ready_Timeout) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetMetricsHandle(client);

    EXPECT_TRUE(module.Ready().Get(std::chrono::milliseconds(50)).empty());
}

} // namespace test
} // namespace metrics
} // namespace core
} // namespace firebolt
