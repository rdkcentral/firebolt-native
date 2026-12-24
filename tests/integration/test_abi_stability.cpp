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

// ABI stability test: this binary is compiled separately from libfirebolt-core
// and links against the shared library, so exercising the public API here
// verifies the Pimpl boundary holds. The dlopen check verifies the library
// resolves by its SO_VERSIONed soname.

#include <gtest/gtest.h>

#include <dlfcn.h>

#include <chrono>
#include <memory>
#include <string>

#include "test_helpers.h"

#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Device.h"
#include "firebolt/common/operations/IntOperation.h"

namespace firebolt {
namespace core {
namespace test {

TEST(AbiStability, SharedLibraryLoadsBySoname) {
    // The soname embeds the SO_VERSION (src/core/SO_VERSION); loading by
    // soname fails if the versioned ABI file is missing or renamed.
    void* handle = dlopen("libfirebolt-core.so.5", RTLD_NOW | RTLD_LOCAL);
    ASSERT_NE(handle, nullptr) << "dlopen failed: " << dlerror();
    dlclose(handle);
}

TEST(AbiStability, PublicApiAcrossSharedLibraryBoundary) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult(R"("LivingRoomTV")"));

    auto& device = device::GetDeviceHandle(client);
    auto name = device.GetName().Get(std::chrono::milliseconds(500));
    EXPECT_EQ(name, "LivingRoomTV");
}

TEST(AbiStability, CommonOperationResolvesFromCoreLibrary) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("42"));

    firebolt::common::IntOperation op(client.Send("test.int", "{}"));
    EXPECT_EQ(op.Get(std::chrono::milliseconds(500)), 42);
}

TEST(AbiStability, SubscriptionAcrossSharedLibraryBoundary) {
    auto transport = std::make_shared<firebolt::test::MockTextTransport>();
    FireboltClient client(transport);

    transport->SetAutoResponder(firebolt::test::AlwaysResult("{}"));

    auto& device = device::GetDeviceHandle(client);
    firebolt::test::PublishedValue<std::string> event;
    auto subscription = device.OnNameChanged(
        [&](const std::string& value, bool) {
            event.Publish(value);
        });
    ASSERT_TRUE(subscription.IsActive());

    transport->EmitEvent("device.onNameChanged", R"("Bedroom TV")");
    ASSERT_TRUE(event.Wait());

    EXPECT_EQ(event.value, "Bedroom TV");
}

} // namespace test
} // namespace core
} // namespace firebolt
