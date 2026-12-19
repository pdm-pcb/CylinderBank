#include "CylinderBank/vulkan/devices/device_feature_chain.hpp"

#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

static_assert(noexcept(make_device_feature_chain({ })));

TEST(DeviceFeatureChainTests, DoesNotEnableUnrequestedFeatures)
{
    auto const chain = make_device_feature_chain({});

    auto const &features10 = chain.get<vk::PhysicalDeviceFeatures2>().features;
    auto const &features13 = chain.get<vk::PhysicalDeviceVulkan13Features>();

    EXPECT_EQ(features10.fillModeNonSolid,  vk::False);
    EXPECT_EQ(features10.samplerAnisotropy, vk::False);
    EXPECT_EQ(features13.synchronization2,  vk::False);
    EXPECT_EQ(features13.dynamicRendering,  vk::False);
}

TEST(DeviceFeatureChainTests, EnablesEverybody)
{
    auto const chain = make_device_feature_chain({
        .fill_mode_nonsolid = true,
        .sampler_anisotropy = true,
        .sync2              = true,
        .dynamic_rendering  = true,
    });

    auto const &features10 = chain.get<vk::PhysicalDeviceFeatures2>().features;
    auto const &features13 = chain.get<vk::PhysicalDeviceVulkan13Features>();

    EXPECT_EQ(features10.fillModeNonSolid,  vk::True);
    EXPECT_EQ(features10.samplerAnisotropy, vk::True);
    EXPECT_EQ(features13.synchronization2,  vk::True);
    EXPECT_EQ(features13.dynamicRendering,  vk::True);
}

TEST(DeviceFeatureChainTests, EnablesSync2)
{
    auto const chain = make_device_feature_chain({
        .sync2 = true,
    });

    auto const &features13 = chain.get<vk::PhysicalDeviceVulkan13Features>();

    EXPECT_EQ(features13.synchronization2, vk::True);
    EXPECT_EQ(features13.dynamicRendering, vk::False);
}

TEST(DeviceFeatureChainTests, EnablesDynamicRendering)
{
    auto const chain = make_device_feature_chain({
        .dynamic_rendering = true,
    });

    auto const &features13 = chain.get<vk::PhysicalDeviceVulkan13Features>();

    EXPECT_EQ(features13.synchronization2, vk::False);
    EXPECT_EQ(features13.dynamicRendering, vk::True);
}

TEST(DeviceFeatureChainTests, EnablesFillModeNonSolid)
{
    auto const chain = make_device_feature_chain({
        .fill_mode_nonsolid = true,
    });

    auto const &features10 = chain.get<vk::PhysicalDeviceFeatures2>().features;

    EXPECT_EQ(features10.fillModeNonSolid,  vk::True);
    EXPECT_EQ(features10.samplerAnisotropy, vk::False);
}

TEST(DeviceFeatureChainTests, EnablesSamplerAnisotropy)
{
    auto const chain = make_device_feature_chain({
        .sampler_anisotropy = true,
    });

    auto const &features10 = chain.get<vk::PhysicalDeviceFeatures2>().features;

    EXPECT_EQ(features10.fillModeNonSolid,  vk::False);
    EXPECT_EQ(features10.samplerAnisotropy, vk::True);
}

} // namespace cb::vulkan