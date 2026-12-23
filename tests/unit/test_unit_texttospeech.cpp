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
#include "firebolt/core/TextToSpeech.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace texttospeech {
namespace test {

TEST(UnitTextToSpeech, Pause_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetTextToSpeechHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({"status":0,"success":true})"));
    auto result = module.Pause(7).Get(std::chrono::milliseconds(500));
    EXPECT_TRUE(result.success);
    EXPECT_NE(transport->LastSentMessage().find("texttospeech.pause"), std::string::npos);
}

TEST(UnitTextToSpeech, GetSpeechState_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetTextToSpeechHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({"speechstate":"idle","status":0,"success":true})"));
    auto result = module.Getspeechstate(7).Get(std::chrono::milliseconds(500));
    EXPECT_TRUE(result.success);
    EXPECT_NE(transport->LastSentMessage().find("texttospeech.getSpeechState"), std::string::npos);
}

TEST(UnitTextToSpeech, ListVoices_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetTextToSpeechHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({"voices":["en-US","es-ES"],"status":0,"success":true})"));
    auto result = module.Listvoices().Get(std::chrono::milliseconds(500));
    ASSERT_EQ(result.voices.size(), 2u);
    EXPECT_EQ(result.voices[0], "en-US");
}

TEST(UnitTextToSpeech, OnSpeechComplete_EventAndUnsubscribe) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetTextToSpeechHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    uint64_t utteranceId = 0;
    auto sub = module.OnSpeechComplete([&](uint64_t payload, bool cancelled) {
        received = true;
        utteranceId = payload;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("texttospeech.onSpeechComplete", "9");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));
    EXPECT_EQ(utteranceId, 9u);

    size_t before = transport->SentCount();
    sub.Unsubscribe();
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > before; }));
}

TEST(UnitTextToSpeech, Resume_Error) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetTextToSpeechHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysError("not paused"));
    bool errorCalled = false;
    auto op = module.Resume(7);
    op.OnError([&](const std::string&) { errorCalled = true; });
    op.Then([](const auto&) {});
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return errorCalled; }));
}

} // namespace test
} // namespace texttospeech
} // namespace core
} // namespace firebolt
