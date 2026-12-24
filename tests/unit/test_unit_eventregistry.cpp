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

#include "firebolt/common/EventRegistry.h"

#include <gtest/gtest.h>

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace firebolt {
namespace common {
namespace test {

TEST(UnitEventRegistry, MoveConstructorTransfersListenersAndSourceIsSafe) {
    EventRegistry src;
    std::atomic<int> calls{0};
    uint64_t handleId = 0;
    uint64_t gatewayId = 0;
    ASSERT_TRUE(src.AddListener("test.event",
                                [&](const std::string&) { calls++; },
                                1, handleId, gatewayId));

    EventRegistry dst(std::move(src));

    // The moved-from source has a null Impl; its destruction at scope end
    // must not crash.
    dst.DeliverEvent("test.event", "{}");
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return calls.load() == 1; }));
}

TEST(UnitEventRegistry, MoveAssignmentCancelsDestinationRegistrations) {
    EventRegistry dst;
    std::atomic<int> dstPayloadCalls{0};
    uint64_t handleId = 0;
    uint64_t gatewayId = 0;
    ASSERT_TRUE(dst.AddListener("old.event",
                                [&](const std::string& payload) {
                                    if (!payload.empty()) {
                                        dstPayloadCalls++;
                                    }
                                },
                                1, handleId, gatewayId));

    EventRegistry src;
    std::atomic<int> srcCalls{0};
    ASSERT_TRUE(src.AddListener("new.event",
                                [&](const std::string&) { srcCalls++; },
                                2, handleId, gatewayId));

    dst = std::move(src);

    // The destination's previous listener was cancelled during the move; the
    // source's listener now belongs to dst.
    dst.DeliverEvent("old.event", "{}");
    dst.DeliverEvent("new.event", "{}");

    EXPECT_TRUE(firebolt::test::WaitFor([&] { return srcCalls.load() == 1; }));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(dstPayloadCalls.load(), 0);
}

TEST(UnitEventRegistry, SelfMoveAssignmentIsSafe) {
    EventRegistry registry;
    std::atomic<int> calls{0};
    uint64_t handleId = 0;
    uint64_t gatewayId = 0;
    ASSERT_TRUE(registry.AddListener("test.event",
                                     [&](const std::string&) { calls++; },
                                     1, handleId, gatewayId));

    // Self-assignment is deliberate here; suppress the self-move warning.
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wself-move"
#endif
    registry = std::move(registry);
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

    registry.DeliverEvent("test.event", "{}");
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return calls.load() == 1; }));
}

namespace {

// Occupies the shared dispatcher thread with a blocking callback delivered
// through a separate registry, so cancellation work posted afterwards stays
// queued. Returns once the blocker is running; call releaseBlocker to free it.
struct DispatcherBlocker {
    EventRegistry registry;
    std::shared_ptr<std::atomic<bool>> entered = std::make_shared<std::atomic<bool>>(false);
    std::shared_ptr<std::atomic<bool>> release = std::make_shared<std::atomic<bool>>(false);

    DispatcherBlocker() {
        uint64_t handleId = 0;
        uint64_t gatewayId = 0;
        registry.AddListener("block.event",
                             [entered = entered, release = release](const std::string&) {
                                 entered->store(true);
                                 while (!release->load()) {
                                     std::this_thread::sleep_for(std::chrono::milliseconds(1));
                                 }
                             },
                             1, handleId, gatewayId);
        registry.DeliverEvent("block.event", "{}");
    }

    ~DispatcherBlocker() {
        // Ensure the blocker never outlives the test even on failure.
        release->store(true);
    }
};

} // namespace

TEST(UnitEventRegistry, CancelSubscriptionWaitsForQueuedCancellationCallbacks) {
    DispatcherBlocker blocker;
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return blocker.entered->load(); }));

    EventRegistry registry;
    uint64_t handleId = 0;
    uint64_t gatewayId = 0;

    // Cancellation deliveries carry an empty payload.
    auto cancelled = std::make_shared<std::atomic<int>>(0);
    ASSERT_TRUE(registry.AddListener("cancel.event",
                                     [cancelled](const std::string& payload) {
                                         if (payload.empty()) {
                                             cancelled->fetch_add(1);
                                         }
                                     },
                                     2, handleId, gatewayId));

    std::atomic<bool> cancelReturned{false};
    std::thread cancelThread([&] {
        registry.CancelSubscription("cancel.event");
        cancelReturned.store(true);
    });

    // While the dispatcher is blocked, CancelSubscription must still be
    // waiting for the queued cancellation callback (previously it returned
    // early because the callback was not counted until execution started).
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_FALSE(cancelReturned.load());
    EXPECT_EQ(cancelled->load(), 0);

    blocker.release->store(true);
    cancelThread.join();

    EXPECT_TRUE(cancelReturned.load());
    EXPECT_EQ(cancelled->load(), 1);
}

TEST(UnitEventRegistry, CancelAllWaitsForQueuedCancellationCallbacks) {
    DispatcherBlocker blocker;
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return blocker.entered->load(); }));

    EventRegistry registry;
    uint64_t handleId = 0;
    uint64_t gatewayId = 0;

    auto cancelled = std::make_shared<std::atomic<int>>(0);
    ASSERT_TRUE(registry.AddListener("cancel.event",
                                     [cancelled](const std::string& payload) {
                                         if (payload.empty()) {
                                             cancelled->fetch_add(1);
                                         }
                                     },
                                     2, handleId, gatewayId));

    std::atomic<bool> cancelReturned{false};
    std::thread cancelThread([&] {
        registry.CancelAll();
        cancelReturned.store(true);
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    EXPECT_FALSE(cancelReturned.load());
    EXPECT_EQ(cancelled->load(), 0);

    blocker.release->store(true);
    cancelThread.join();

    EXPECT_TRUE(cancelReturned.load());
    EXPECT_EQ(cancelled->load(), 1);
}

TEST(UnitEventRegistry, ExpectedRequestIdGuardsCancelAndDeliver) {
    EventRegistry registry;
    uint64_t handleId = 0;
    uint64_t gatewayId = 0;

    auto payloads = std::make_shared<std::vector<std::string>>();
    auto payloadMutex = std::make_shared<std::mutex>();
    ASSERT_TRUE(registry.AddListener("guard.event",
                                     [payloads, payloadMutex](const std::string& payload) {
                                         std::lock_guard<std::mutex> lock(*payloadMutex);
                                         payloads->push_back(payload);
                                     },
                                     42, handleId, gatewayId));

    // A stale request ID (e.g. a send job from a previous connection) must
    // neither cancel the subscription nor deliver events to it.
    registry.CancelSubscription("guard.event", true, 99);
    registry.DeliverEvent("guard.event", "{}", 99);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    {
        std::lock_guard<std::mutex> lock(*payloadMutex);
        EXPECT_TRUE(payloads->empty());
    }

    // The owning request ID still works for both paths.
    registry.DeliverEvent("guard.event", "{}", 42);
    EXPECT_TRUE(firebolt::test::WaitFor([&] {
        std::lock_guard<std::mutex> lock(*payloadMutex);
        return payloads->size() == 1;
    }));
    registry.CancelSubscription("guard.event", true, 42);
    EXPECT_TRUE(firebolt::test::WaitFor([&] {
        std::lock_guard<std::mutex> lock(*payloadMutex);
        return payloads->size() == 2 && payloads->back().empty();
    }));
}

TEST(UnitEventRegistry, CancelAllFromDispatcherThreadDoesNotDeadlock) {
    EventRegistry registry;
    uint64_t handleId = 0;
    uint64_t gatewayId = 0;

    auto cancelAllDone = std::make_shared<std::atomic<bool>>(false);
    auto firstDelivery = std::make_shared<std::atomic<bool>>(true);
    ASSERT_TRUE(registry.AddListener("test.event",
                                     [firstDelivery, &registry, cancelAllDone](const std::string&) {
                                         if (firstDelivery->exchange(false)) {
                                             // Runs on the dispatcher thread; the
                                             // teardown barrier must not deadlock.
                                             registry.CancelAll();
                                             cancelAllDone->store(true);
                                         }
                                     },
                                     1, handleId, gatewayId));

    registry.DeliverEvent("test.event", "{}");
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return cancelAllDone->load(); }));
}

} // namespace test
} // namespace common
} // namespace firebolt
