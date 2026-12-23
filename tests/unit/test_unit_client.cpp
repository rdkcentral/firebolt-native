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

#include "firebolt/core/FireboltClient.h"

#include "test_helpers.h"

#include <gtest/gtest.h>

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

namespace {

struct DummyInterface {
    virtual ~DummyInterface() = default;
};

struct DummyImpl : DummyInterface {
};

std::shared_ptr<void> MakeDummy() {
    return std::shared_ptr<void>(std::make_shared<DummyImpl>());
}

} // namespace

TEST(ClientInterfaceRegistry, SameClientReturnsSameInstance)
{
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    firebolt::core::FireboltClient client(transport);

    auto first = client.GetInterface(typeid(DummyInterface), MakeDummy);
    auto second = client.GetInterface(typeid(DummyInterface), MakeDummy);

    EXPECT_EQ(first.get(), second.get());
}

TEST(ClientInterfaceRegistry, DifferentClientsGetDistinctInstances)
{
    auto transportA = std::make_shared<firebolt::test::MockTextTransport>();
    auto transportB = std::make_shared<firebolt::test::MockTextTransport>();
    firebolt::core::FireboltClient clientA(transportA);
    firebolt::core::FireboltClient clientB(transportB);

    auto instanceA = clientA.GetInterface(typeid(DummyInterface), MakeDummy);
    auto instanceB = clientB.GetInterface(typeid(DummyInterface), MakeDummy);

    EXPECT_NE(instanceA.get(), instanceB.get());
}

TEST(ClientInterfaceRegistry, InstancesDestroyedWithClient)
{
    std::weak_ptr<void> weak;
    {
        auto transport = std::make_shared<firebolt::test::MockTextTransport>();
        firebolt::core::FireboltClient client(transport);
        auto instance = client.GetInterface(typeid(DummyInterface), MakeDummy);
        weak = instance;
    }

    EXPECT_TRUE(weak.expired());
}

TEST(ClientInterfaceRegistry, ConcurrentCallsCreateSingleInstance)
{
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    firebolt::core::FireboltClient client(transport);

    std::atomic<int> factoryCalls{0};
    auto factory = [&factoryCalls]() -> std::shared_ptr<void> {
        factoryCalls++;
        return MakeDummy();
    };

    std::vector<std::shared_ptr<void>> results(8);
    std::vector<std::thread> threads;
    for (size_t i = 0; i < results.size(); ++i) {
        threads.emplace_back([&client, &factory, &results, i]() {
            results[i] = client.GetInterface(typeid(DummyInterface), factory);
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }

    EXPECT_EQ(factoryCalls.load(), 1);
    for (const auto& result : results) {
        EXPECT_EQ(result.get(), results.front().get());
    }
}

TEST(ClientPimpl, SendDeliversRequestAndResolvesResponse)
{
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    firebolt::core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("42"));

    auto operation = client.Send("test.method", "{\"key\":\"value\"}");

    ASSERT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() == 1u; }));
    auto sent = transport->LastSentMessage();
    EXPECT_NE(sent.find("test.method"), std::string::npos);
    EXPECT_NE(sent.find("{\"key\":\"value\"}"), std::string::npos);

    auto response = operation.Get(std::chrono::milliseconds(500));
    EXPECT_NE(response.find("\"result\":42"), std::string::npos);
}

TEST(ClientPimpl, SubscribeDeliversEventsAndUnsubscribes)
{
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    firebolt::core::FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));

    bool eventReceived = false;
    std::string payload;
    auto subscription = client.Subscribe("test.event",
        [&](const std::string& message) {
            eventReceived = true;
            payload = message;
        });

    ASSERT_TRUE(subscription.IsActive());
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > 0u; }));

    transport->EmitEvent("test.event", R"({"value":7})");
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return eventReceived; }));
    EXPECT_NE(payload.find("7"), std::string::npos);

    subscription.Unsubscribe();
    EXPECT_FALSE(subscription.IsActive());
}

TEST(ClientPimpl, ClientCanBeRecreatedOnSameTransport)
{
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("\"ok\""));

    {
        firebolt::core::FireboltClient client(transport);
        auto first = client.Send("test.first", "{}").Get(std::chrono::milliseconds(500));
        EXPECT_NE(first.find("\"result\":\"ok\""), std::string::npos);
    }

    {
        firebolt::core::FireboltClient client(transport);
        auto second = client.Send("test.second", "{}").Get(std::chrono::milliseconds(500));
        EXPECT_NE(second.find("\"result\":\"ok\""), std::string::npos);
    }

    EXPECT_EQ(transport->SentCount(), 2u);
}
