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
#include "firebolt/core/Localization.h"

#include <gtest/gtest.h>

namespace firebolt {
namespace core {
namespace localization {
namespace test {

TEST(UnitLocalization, GetCountry_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetLocalizationHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"("US")"));
    EXPECT_EQ(module.GetCountry().Get(std::chrono::milliseconds(500)), "US");
    EXPECT_NE(transport->LastSentMessage().find("localization.country"), std::string::npos);
}

TEST(UnitLocalization, GetPreferredAudioLanguages_SyncResult) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetLocalizationHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"(["en","es"])"));
    auto result = module.GetPreferredaudiolanguages().Get(std::chrono::milliseconds(500));
    ASSERT_EQ(result.size(), 2u);
    EXPECT_EQ(result[0], "en");
}

TEST(UnitLocalization, OnCountryChanged_EventAndUnsubscribe) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);
    auto& module = GetLocalizationHandle(client);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));
    bool received = false;
    std::string value;
    auto sub = module.OnCountryChanged([&](const std::string& payload, bool cancelled) {
        received = true;
        value = payload;
    });
    ASSERT_TRUE(sub.IsActive());

    transport->EmitEvent("localization.onCountryChanged", R"("CA")");
    ASSERT_TRUE(firebolt::test::WaitFor([&] { return received; }));
    EXPECT_EQ(value, "CA");

    size_t before = transport->SentCount();
    sub.Unsubscribe();
    EXPECT_TRUE(firebolt::test::WaitFor([&] { return transport->SentCount() > before; }));
}

} // namespace test
} // namespace localization
} // namespace core
} // namespace firebolt
