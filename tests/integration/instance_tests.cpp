#include <gtest/gtest.h>

#include <CylinderBank/vulkan/Instance.hpp>

namespace cb::vulkan
{

TEST(InstanceIntegration, CreatesHeadlessInstance)
{
    Instance const instance { };
    EXPECT_TRUE(static_cast<bool>(*instance.native()));
}

TEST(InstanceIntegration, NegotiatesApiVersion)
{
    vk::raii::Context const context;

    auto const available_version = context.enumerateInstanceVersion();

    auto const expected_version =
        available_version >= vk::ApiVersion14
        ? vk::ApiVersion14
        : vk::ApiVersion13;

    Instance const instance { };

    EXPECT_EQ(instance.api_version(), expected_version);
}

} // namespace cb::vulkan