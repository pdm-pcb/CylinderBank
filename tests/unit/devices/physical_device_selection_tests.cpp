#include <gtest/gtest.h>

#include "CylinderBank/vulkan/devices/physical_device_selection.hpp"
#include "make_physical_device.hpp"

namespace cb::vulkan
{

TEST(PhysicalDeviceSelectionTests, RejectsEmptyDeviceList)
{
    auto const result = select_physical_device(
        { },
        { },
        vk::ApiVersion14
    );

    EXPECT_FALSE(result.has_value());
}

TEST(PhysicalDeviceSelectionTests, SelectsSuitableDevice)
{
    std::array const devices { make_physical_device() };

    auto const result = select_physical_device(
        devices,
        { },
        vk::ApiVersion14
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 0U);
}

TEST(PhysicalDeviceSelectionTests, IgnoresUnsuitableSingleGPU)
{
    auto discrete_gpu = make_physical_device();
    discrete_gpu.features.dynamic_rendering = false;

    auto integrated_gpu = make_physical_device();
    integrated_gpu.type = vk::PhysicalDeviceType::eIntegratedGpu;

    std::array const devices { discrete_gpu, integrated_gpu };

    auto const result = select_physical_device(
        devices,
        { },
        vk::ApiVersion14
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 1U);
}

TEST(PhysicalDeviceSelectionTests, IgnoresMultipleUnsuitableGPUs)
{
    auto gpu_a = make_physical_device();
    gpu_a.features.dynamic_rendering = false;

    auto gpu_b = make_physical_device();
    gpu_b.features.sync2 = false;

    std::array const devices { gpu_a, gpu_b };

    auto const result = select_physical_device(
        devices,
        { },
        vk::ApiVersion14
    );

    ASSERT_FALSE(result.has_value());
}

TEST(PhysicalDeviceSelectionTests, PrefersDiscreteGPU)
{
    auto integrated_gpu = make_physical_device();
    integrated_gpu.type = vk::PhysicalDeviceType::eIntegratedGpu;

    auto discrete_gpu = make_physical_device();

    std::array const devices { integrated_gpu, discrete_gpu };

    auto const result = select_physical_device(
        devices,
        { },
        vk::ApiVersion14
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 1U);
}

TEST(PhysicalDeviceSelectionTests, PrefersHigherApiVersion)
{
    auto older_gpu = make_physical_device();
    older_gpu.api_version = vk::ApiVersion13;

    auto newer_gpu = make_physical_device();

    std::array const devices { older_gpu, newer_gpu };

    auto const result = select_physical_device(
        devices,
        { },
        vk::ApiVersion14
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 1U);
}

TEST(PhysicalDeviceSelectionTests, PrefersFirstEquivalentDevice)
{
    std::array const devices {
        make_physical_device(),
        make_physical_device(),
    };

    auto const result = select_physical_device(
        devices,
        { },
        vk::ApiVersion14
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 0U);
}

} // namespace cb::vulkan