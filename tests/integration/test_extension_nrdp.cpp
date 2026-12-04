/*
 * Integration test for extension path using ExampleTransport
 */

#include "firebolt/transport/ExampleTransport.h"
#include "firebolt/core/FireboltClient.h"
#include "firebolt/extension/NRDP/nrdp.h"
#include <gtest/gtest.h>

namespace firebolt {
namespace extension {
namespace nrdp {
namespace test {

TEST(NRDPIntegration, Instantiation)
{
    auto transport = std::make_shared<transport::ExampleTransport>();
    core::FireboltClient client(transport);

    NRDP nrdp(client);

    ASSERT_TRUE(true);
}

} // namespace test
} // namespace nrdp
} // namespace extension
} // namespace firebolt
