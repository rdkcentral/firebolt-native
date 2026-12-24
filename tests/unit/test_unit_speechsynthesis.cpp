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
#include "firebolt/core/SpeechSynthesis.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace speechsynthesis {
namespace test {

TEST(UnitSpeechSynthesis, Voices_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetSpeechSynthesisHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"([{"name":"voice1","lang":"en","default":true}])"));
    auto result = module.Voices().Get(std::chrono::milliseconds(500));
    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0].name, "voice1");
    EXPECT_TRUE(result[0].defaultValue);
    EXPECT_NE(transport->LastSentMessage().find("speechsynthesis.voices"), std::string::npos);
}

TEST(UnitSpeechSynthesis, Cancel_Timeout) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetSpeechSynthesisHandle(client);

    auto op = module.Cancel(1);
    EXPECT_TRUE(op.Get(std::chrono::milliseconds(50)).empty());
    EXPECT_NE(transport->LastSentMessage().find("speechsynthesis.cancel"), std::string::npos);
}

TEST(UnitSpeechSynthesis, Pause_Error) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetSpeechSynthesisHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("not speaking"));
    std::atomic<bool> errorCalled{false};
    auto op = module.Pause(1);
    op.OnError([&](const std::string&) { errorCalled.store(true); });
    op.Then([](const auto&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled.load(); }));
}

} // namespace test
} // namespace speechsynthesis
} // namespace core
} // namespace firebolt
