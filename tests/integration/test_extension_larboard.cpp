/*
 * Integration test for extension path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/extension/Larboard/larboard.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace extension {
namespace larboard {
namespace test {

TEST(LarboardIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    core::FireboltClient client(transport);

    auto& larboard = GetLarboardHandle(client);

    ASSERT_TRUE(true);
}
} // namespace test
} // namespace larboard
} // namespace extension
} // namespace firebolt
