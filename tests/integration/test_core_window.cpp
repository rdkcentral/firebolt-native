/*
 * Integration test for core path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/core/Window.h"
#include <gtest/gtest.h>
#include <thread>
#include <chrono>

namespace firebolt {
namespace core {
namespace window {
namespace test {

TEST(WindowIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    FireboltClient client(transport);

    auto& window = GetWindowHandle(client);

    ASSERT_TRUE(true);
}
} // namespace test
} // namespace window
} // namespace core
} // namespace firebolt
