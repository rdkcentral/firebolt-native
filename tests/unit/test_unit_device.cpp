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
#include "firebolt/core/Device.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace device {
namespace test {

TEST(UnitDevice, GetName_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetDeviceHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"("LivingRoomTV")"));
    EXPECT_EQ(module.GetName().Get(std::chrono::milliseconds(500)), "LivingRoomTV");
    EXPECT_NE(transport->LastSentMessage().find("device.name"), std::string::npos);
}

TEST(UnitDevice, Uid_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetDeviceHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"("uid-123")"));
    EXPECT_EQ(module.Uid().Get(std::chrono::milliseconds(500)), "uid-123");
}

TEST(UnitDevice, GetHdr_ErrorResponse) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetDeviceHandle(client);

    // HdrCapabilitiesOperation exposes no OnError; an error response parses to
    // a default-constructed HdrCapabilities (all fields guarded by has()).
    transport->SetAutoResponder(firebolt::test::AlwaysError("unsupported"));
    auto result = module.GetHdr().Get(std::chrono::milliseconds(500));
    EXPECT_FALSE(result.hdr10);
    EXPECT_FALSE(result.hdr10Plus);
}

TEST(UnitDevice, Device_MoveAssignment) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);

    Device first(client);
    Device second(client);
    second = std::move(first);

    // The moved-to object must remain fully functional.
    second.GetName();
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > 0u; }));
}

TEST(UnitDevice, HdrCapabilitiesSubscription_MoveAssignment) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    FireboltClient client(transport);
    auto& module = GetDeviceHandle(client);

    HdrCapabilitiesSubscription source = module.OnHdrChanged(
        [](const HdrCapabilities&, bool) {});
    HdrCapabilitiesSubscription target = module.OnHdrChanged(
        [](const HdrCapabilities&, bool) {});
    ASSERT_TRUE(source.IsActive());
    ASSERT_TRUE(target.IsActive());

    target = std::move(source);

    EXPECT_TRUE(target.IsValid());
    EXPECT_TRUE(target.IsActive());
}

} // namespace test
} // namespace device
} // namespace core
} // namespace firebolt
