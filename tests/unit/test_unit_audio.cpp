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
#include "firebolt/core/Audio.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace audio {
namespace test {

TEST(UnitAudio, GetMute_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetAudioHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("true"));
    EXPECT_TRUE(module.GetMute().Get(std::chrono::milliseconds(500)));
    EXPECT_NE(transport->LastSentMessage().find("audio.mute"), std::string::npos);
}

TEST(UnitAudio, GetVolume_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetAudioHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("42"));
    EXPECT_EQ(module.GetVolume().Get(std::chrono::milliseconds(500)), 42u);
}

TEST(UnitAudio, OnMuteChanged_EventAndUnsubscribe) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetAudioHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    bool value = false;
    auto sub = module.OnMuteChanged([&](bool payload, bool cancelled) {
        received = true;
        value = payload;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("audio.onMuteChanged", "true");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));
    EXPECT_TRUE(value);

    size_t before = transport->SentCount();
    sub.Unsubscribe();
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > before; }));
}

} // namespace test
} // namespace audio
} // namespace core
} // namespace firebolt
