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

#include <atomic>
#include <thread>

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
    firebolt::test::PublishedValue<bool> event;
    auto sub = module.OnMuteChanged([&](bool payload, bool) { event.Publish(payload); });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("audio.onMuteChanged", "true");
    ASSERT_TRUE(event.Wait());
    EXPECT_TRUE(event.value);

    size_t before = transport->SentCount();
    sub.Unsubscribe();
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > before; }));
}

TEST(UnitAudio, OnMuteChanged_OnEventReceivesEventsAndCancellation) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetAudioHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    std::atomic<int> positionalCalls{0};
    auto sub = module.OnMuteChanged([&](bool, bool) { positionalCalls.fetch_add(1); });
    ASSERT_TRUE(sub.IsActive());

    struct EventResult {
        bool value = false;
        bool cancelled = true;
    };
    firebolt::test::PublishedValue<EventResult> event;
    sub.OnEvent([&](bool payload, bool cancelled) { event.Publish({payload, cancelled}); });

    transport->EmitEvent("audio.onMuteChanged", "true");
    ASSERT_TRUE(event.Wait());
    EXPECT_TRUE(event.value.value);
    EXPECT_FALSE(event.value.cancelled);
    // The positional listener and the OnEvent handler are independent
    // registrations on the same dispatch path.
    EXPECT_EQ(positionalCalls.load(), 1);

    // Connection loss cancels all subscriptions; OnEvent must observe it.
    std::atomic<bool> cancelReceived{false};
    sub.OnEvent([&](bool, bool cancelled) {
        if (cancelled) {
            cancelReceived.store(true);
        }
    });
    transport->setConnected(false);
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return cancelReceived.load(); }));
}

TEST(UnitAudio, Subscribe_SendFailureCancelsSubscriptionAndAllowsRetry) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    transport->SetSendOk(false);
    FireboltClient client(transport);
    auto& module = GetAudioHandle(client);

    std::atomic<bool> cancelled{false};
    auto sub = module.OnMuteChanged([&](bool, bool c) {
        if (c) {
            cancelled.store(true);
        }
    });

    // The queued subscribe request fails on the sender thread; the failure
    // handler must remove the request mapping and cancel the subscription.
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return cancelled.load(); }));
    EXPECT_FALSE(sub.IsActive());

    // With sends working again, a new subscription retries the gateway call.
    transport->SetSendOk(true);
    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    size_t before = transport->SentCount();
    auto sub2 = module.OnMuteChanged([](bool, bool) {});
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > before; }));
    EXPECT_TRUE(sub2.IsActive());
}

TEST(UnitAudio, DisconnectInvalidatesQueuedSends) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    FireboltClient client(transport);
    auto& module = GetAudioHandle(client);

    // Block the first send inside the transport so a second request stays
    // queued while the connection drops.
    std::atomic<bool> hookEntered{false};
    std::atomic<bool> releaseHook{false};
    std::atomic<bool> hookUsed{false};
    transport->SetSendHook([&] {
        if (!hookUsed.exchange(true)) {
            hookEntered.store(true);
            while (!releaseHook.load()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
        }
    });

    auto op1 = module.GetMute();
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return hookEntered.load(); }));

    // Queued behind the blocked send; its operation is failed by the
    // disconnect drain, so the job must never reach the transport.
    auto op2 = module.GetVolume();

    transport->setConnected(false);
    releaseHook.store(true);

    // A request issued after reconnect belongs to the new generation.
    transport->setConnected(true);
    auto op3 = module.GetMute();

    ASSERT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() >= 2; }));

    // mute (blocked send completed), mute (post-reconnect) — the stale
    // volume request was skipped and never transmitted.
    auto sent = transport->SentMessages();
    ASSERT_EQ(sent.size(), 2u);
    EXPECT_NE(sent[0].find("audio.mute"), std::string::npos);
    EXPECT_NE(sent[1].find("audio.mute"), std::string::npos);
    for (const auto& message : sent) {
        EXPECT_EQ(message.find("audio.volume"), std::string::npos);
    }
}

} // namespace test
} // namespace audio
} // namespace core
} // namespace firebolt
