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

#include "firebolt/crypto/SharedBuffer.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstring>
#include <string>

using namespace firebolt::crypto;

namespace {

class SharedBufferTest : public ::testing::Test {
protected:
    void SetUp() override {
        m_name = "/fb_crypto_test_" + std::to_string(::getpid()) + "_" +
                 std::to_string(m_counter++);
        m_fd = ::shm_open(m_name.c_str(), O_CREAT | O_RDWR, 0600);
        ASSERT_GE(m_fd, 0);
        ASSERT_EQ(::ftruncate(m_fd, kSize), 0);
        void* ptr = ::mmap(nullptr, kSize, PROT_READ | PROT_WRITE, MAP_SHARED, m_fd, 0);
        ASSERT_NE(ptr, MAP_FAILED);
        std::memset(ptr, 0xAB, kSize);
        ::munmap(ptr, kSize);
    }

    void TearDown() override {
        if (m_fd >= 0) ::close(m_fd);
        ::shm_unlink(m_name.c_str());
    }

    static constexpr size_t kSize = 4096;
    int m_fd = -1;
    std::string m_name;
    static int m_counter;
};

int SharedBufferTest::m_counter = 0;

TEST_F(SharedBufferTest, OpenMapDataSizeClose) {
    SharedBuffer buffer;
    ASSERT_TRUE(buffer.open(m_name));
    ASSERT_TRUE(buffer.map());
    ASSERT_TRUE(buffer.isOpen());
    ASSERT_EQ(buffer.size(), kSize);
    ASSERT_EQ(buffer.name(), m_name);
    ASSERT_NE(buffer.data(), nullptr);

    // Verify shared mapping sees the pattern written by the creator.
    for (size_t i = 0; i < kSize; ++i) {
        ASSERT_EQ(buffer.data()[i], 0xAB);
    }

    // Writes through the mapping are visible to other mappings.
    buffer.data()[0] = 0xCD;
    void* check = ::mmap(nullptr, kSize, PROT_READ, MAP_SHARED, m_fd, 0);
    ASSERT_NE(check, MAP_FAILED);
    EXPECT_EQ(static_cast<uint8_t*>(check)[0], 0xCD);
    ::munmap(check, kSize);

    buffer.close();
    EXPECT_FALSE(buffer.isOpen());
    EXPECT_EQ(buffer.data(), nullptr);
    // close() is idempotent.
    EXPECT_NO_THROW(buffer.close());
}

TEST_F(SharedBufferTest, AutoCloseOnDestruction) {
    {
        SharedBuffer buffer;
        ASSERT_TRUE(buffer.open(m_name));
        ASSERT_TRUE(buffer.map());
        EXPECT_TRUE(buffer.isOpen());
    }
    // After destruction the segment still exists (we own it) but the client
    // mapping is released; reopening works fine.
    SharedBuffer again;
    ASSERT_TRUE(again.open(m_name));
    ASSERT_TRUE(again.map());
    EXPECT_TRUE(again.isOpen());
}

TEST_F(SharedBufferTest, CopiesShareMapping) {
    SharedBuffer original;
    ASSERT_TRUE(original.open(m_name));
    ASSERT_TRUE(original.map());

    SharedBuffer copy = original;
    ASSERT_TRUE(copy.isOpen());
    ASSERT_EQ(copy.data(), original.data());
    ASSERT_EQ(copy.size(), original.size());

    original.data()[1] = 0x11;
    EXPECT_EQ(copy.data()[1], 0x11);

    // Closing one copy closes the shared mapping for both.
    original.close();
    EXPECT_FALSE(copy.isOpen());
    EXPECT_EQ(copy.data(), nullptr);
}

TEST_F(SharedBufferTest, IsOpenRequiresMapping) {
    SharedBuffer buffer;
    ASSERT_TRUE(buffer.open(m_name));
    // Descriptor is open but nothing is mapped yet: not ready.
    EXPECT_FALSE(buffer.isOpen());
    EXPECT_EQ(buffer.data(), nullptr);

    ASSERT_TRUE(buffer.map());
    EXPECT_TRUE(buffer.isOpen());
    EXPECT_NE(buffer.data(), nullptr);
}

TEST(SharedBufferMappingFailure, ZeroLengthSegmentIsNotReady) {
    const std::string name = "/fb_crypto_test_zero_" + std::to_string(::getpid());
    int fd = ::shm_open(name.c_str(), O_CREAT | O_RDWR, 0600);
    ASSERT_GE(fd, 0);
    ASSERT_EQ(::ftruncate(fd, 0), 0);
    ::close(fd);

    SharedBuffer buffer("buf-zero", name, 0);
    EXPECT_FALSE(buffer.isOpen());
    EXPECT_EQ(buffer.data(), nullptr);

    ::shm_unlink(name.c_str());
}

TEST_F(SharedBufferTest, OpenNonexistentFails) {
    SharedBuffer buffer;
    EXPECT_FALSE(buffer.open("/fb_crypto_test_does_not_exist"));
    EXPECT_FALSE(buffer.isOpen());
    EXPECT_NO_THROW(buffer.map());
    EXPECT_EQ(buffer.data(), nullptr);
}

TEST_F(SharedBufferTest, BufferIdAndNameAccessors) {
    SharedBuffer buffer("buf-123", m_name, static_cast<uint32_t>(kSize));
    EXPECT_EQ(buffer.bufferId(), "buf-123");
    EXPECT_EQ(buffer.name(), m_name);
    EXPECT_TRUE(buffer.isOpen());
    EXPECT_EQ(buffer.size(), kSize);
    ASSERT_NE(buffer.data(), nullptr);
}

TEST_F(SharedBufferTest, OversizedReportedSizeIsRejected) {
    // Gateway reports more than the fstat-visible object: exposing those
    // bytes would SIGBUS on access, so the buffer must fail to open.
    SharedBuffer buffer("buf-oversize", m_name, static_cast<uint32_t>(kSize * 2));
    EXPECT_FALSE(buffer.isOpen());
    EXPECT_EQ(buffer.size(), 0u);
    EXPECT_EQ(buffer.data(), nullptr);
}

TEST_F(SharedBufferTest, UndersizedReportedSizeIsAccepted) {
    // A smaller reported size safely shrinks the usable region.
    SharedBuffer buffer("buf-small", m_name, static_cast<uint32_t>(kSize / 2));
    EXPECT_TRUE(buffer.isOpen());
    EXPECT_EQ(buffer.size(), kSize / 2);
    ASSERT_NE(buffer.data(), nullptr);
    EXPECT_EQ(buffer.data()[0], 0xAB);
}

} // namespace
