/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/AppSession.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace appsession {
namespace test {

TEST(AppSessionIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& appsession = GetAppSessionHandle(client);

    ASSERT_TRUE(true);
}
} // namespace test
} // namespace appsession
} // namespace core
} // namespace firebolt
