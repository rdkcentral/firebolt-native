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

#include <gtest/gtest.h>

#include "OperationImpl.h"
#include "firebolt/crypto/CryptoOperation.h"

#include <chrono>
#include <thread>

using namespace firebolt::crypto;

namespace {

using LoadKeyImpl = TypedOperationImpl<LoadKeyResult, std::function<void(const LoadKeyResult&)>>;

// Completion callbacks run on the client's callback dispatcher thread, so
// tests must wait for them rather than assuming they ran inline.
template <typename Pred>
void waitFor(Pred&& pred, std::chrono::milliseconds timeout = std::chrono::seconds(5)) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (!pred() && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
    }
}

TEST(OperationPattern, SuccessCompletesAndInvokesCallbacks) {
    auto impl = std::make_shared<LoadKeyImpl>();
    LoadKeyOperation op(impl);

    bool typedCalled = false;
    uint32_t typedKeyId = 0;
    bool rawCalled = false;
    op.Then([&](const LoadKeyResult& result) {
        typedCalled = true;
        typedKeyId = result.keyId;
    });
    impl->Then([&](const uint8_t* data, size_t size) {
        rawCalled = true;
        EXPECT_EQ(size, 4u);
        EXPECT_NE(data, nullptr);
    });

    EXPECT_FALSE(op.isComplete());
    impl->complete(LoadKeyResult{sizeof(LoadKeyResult), 42}, std::vector<uint8_t>{1, 2, 3, 4});

    EXPECT_TRUE(op.isComplete());
    EXPECT_FALSE(op.getError().has_value());
    waitFor([&] { return typedCalled && rawCalled; });
    EXPECT_TRUE(typedCalled);
    EXPECT_EQ(typedKeyId, 42u);
    EXPECT_TRUE(rawCalled);
}

TEST(OperationPattern, ErrorCompletionInvokesOnError) {
    auto impl = std::make_shared<LoadKeyImpl>();
    LoadKeyOperation op(impl);

    bool errorCalled = false;
    CryptoError received = CryptoError::NONE;
    op.OnError([&](CryptoError error) {
        errorCalled = true;
        received = error;
    });

    impl->completeError(CryptoError::INVALID_KEY_ID);

    EXPECT_TRUE(op.isComplete());
    ASSERT_TRUE(op.getError().has_value());
    EXPECT_EQ(*op.getError(), CryptoError::INVALID_KEY_ID);
    waitFor([&] { return errorCalled; });
    EXPECT_TRUE(errorCalled);
    EXPECT_EQ(received, CryptoError::INVALID_KEY_ID);
}

TEST(OperationPattern, GetBlocksUntilComplete) {
    auto impl = std::make_shared<LoadKeyImpl>();
    LoadKeyOperation op(impl);

    uint8_t buffer[16] = {};
    size_t size = sizeof(buffer);
    EXPECT_FALSE(op.get(buffer, &size, 50));  // times out while incomplete

    impl->complete(LoadKeyResult{sizeof(LoadKeyResult), 7}, std::vector<uint8_t>{9, 8, 7});

    size = sizeof(buffer);
    ASSERT_TRUE(op.get(buffer, &size, 1000));
    EXPECT_EQ(size, 3u);
    EXPECT_EQ(buffer[0], 9);
}

TEST(OperationPattern, GetReturnsFalseOnError) {
    auto impl = std::make_shared<LoadKeyImpl>();
    LoadKeyOperation op(impl);

    uint8_t buffer[16] = {};
    size_t size = sizeof(buffer);
    impl->completeError(CryptoError::OPERATION_FAILED);

    EXPECT_FALSE(op.get(buffer, &size, 1000));
}

TEST(OperationPattern, VoidOperationTypedThen) {
    using FlushImpl = TypedOperationImpl<VoidResult, std::function<void()>>;
    auto impl = std::make_shared<FlushImpl>();
    FlushKeysOperation op(impl);

    bool called = false;
    op.Then([&]() { called = true; });

    impl->complete(VoidResult{}, {});
    waitFor([&] { return called; });
    EXPECT_TRUE(called);
    EXPECT_TRUE(op.isComplete());
}

TEST(OperationPattern, DoubleCompleteIsIgnored) {
    auto impl = std::make_shared<LoadKeyImpl>();
    int calls = 0;
    impl->setThen([&](const LoadKeyResult&) { ++calls; });

    impl->complete(LoadKeyResult{sizeof(LoadKeyResult), 1}, {});
    impl->complete(LoadKeyResult{sizeof(LoadKeyResult), 2}, {});
    impl->completeError(CryptoError::OPERATION_FAILED);

    waitFor([&] { return calls == 1; });
    EXPECT_EQ(calls, 1);
    EXPECT_FALSE(impl->getError().has_value());
}

} // namespace
