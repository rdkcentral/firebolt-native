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
#include "firebolt/core/Advertising.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace advertising {
namespace test {

TEST(UnitAdvertising, AdvertisingId_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetAdvertisingHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"({"ifa":"abc-123","ifa_type":"dpid","lmt":"1"})"));
    auto result = module.Advertisingid().Get(std::chrono::milliseconds(500));
    EXPECT_EQ(result.ifa, "abc-123");
    EXPECT_NE(transport->LastSentMessage().find("advertising.advertisingId"), std::string::npos);
}

TEST(UnitAdvertising, AdvertisingId_ErrorResponse) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetAdvertisingHandle(client);

    // AdvertisingIdOperation exposes no OnError; an error response parses to a
    // value-initialized AdvertisingId (all fields guarded by has()), so the
    // enum members must be defined rather than indeterminate.
    transport->SetAutoResponder(firebolt::test::AlwaysError("not supported"));
    auto result = module.Advertisingid().Get(std::chrono::milliseconds(500));
    EXPECT_TRUE(result.ifa.empty());
    EXPECT_EQ(result.ifa_type, IfaType::Dpid);
    EXPECT_EQ(result.lmt, Lmt::_0);
}

} // namespace test
} // namespace advertising
} // namespace core
} // namespace firebolt
