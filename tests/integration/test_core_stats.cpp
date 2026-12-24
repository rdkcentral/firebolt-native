/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Stats.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace stats {
namespace test {

TEST(StatsIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& stats = GetStatsHandle(client);

    ASSERT_TRUE(true);
}
} // namespace test
} // namespace stats
} // namespace core
} // namespace firebolt
