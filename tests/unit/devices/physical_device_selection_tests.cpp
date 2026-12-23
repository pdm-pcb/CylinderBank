#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"
#include "CylinderBank/vulkan/devices/physical_device_selection.hpp"
#include "mock_physical_device.hpp"

#include <array>
#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST(PhysicalDeviceSelectionTests, RejectsEmptyDeviceList)
{
    auto const result = select_physical_device({ }, { }, vk::ApiVersion14);

    EXPECT_FALSE(result.has_value());
}

TEST(PhysicalDeviceSelectionTests, SelectsSuitableDevice)
{
    std::array const devices { mock_physical_device() };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 0U);
}

TEST(PhysicalDeviceSelectionTests, IgnoresUnsuitableSingleGPU)
{
    auto discrete_gpu = mock_physical_device();
    discrete_gpu.features.dynamic_rendering = false;

    auto integrated_gpu = mock_physical_device();
    integrated_gpu.type = vk::PhysicalDeviceType::eIntegratedGpu;

    std::array const devices { discrete_gpu, integrated_gpu };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 1U);
}

TEST(PhysicalDeviceSelectionTests, IgnoresMultipleUnsuitableGPUs)
{
    auto gpu_a = mock_physical_device();
    gpu_a.features.dynamic_rendering = false;

    auto gpu_b = mock_physical_device();
    gpu_b.features.sync2 = false;

    std::array const devices { gpu_a, gpu_b };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_FALSE(result.has_value());
}

TEST(PhysicalDeviceSelectionTests, PrefersDiscreteGPU)
{
    auto integrated_gpu = mock_physical_device();
    integrated_gpu.type = vk::PhysicalDeviceType::eIntegratedGpu;

    auto discrete_gpu = mock_physical_device();

    std::array const devices { integrated_gpu, discrete_gpu };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 1U);
}

TEST(PhysicalDeviceSelectionTests, PrefersHigherApiVersion)
{
    auto older_gpu = mock_physical_device();
    older_gpu.api_version = vk::ApiVersion13;

    auto newer_gpu = mock_physical_device();

    std::array const devices { older_gpu, newer_gpu };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 1U);
}

TEST(PhysicalDeviceSelectionTests, PrefersFirstEquivalentDevice)
{
    std::array const devices {
        mock_physical_device(),
        mock_physical_device(),
    };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 0U);
}

TEST(PhysicalDeviceTests, PreservesSelectedDevicePlan)
{
    auto integrated_gpu = mock_physical_device();
    integrated_gpu.type = vk::PhysicalDeviceType::eIntegratedGpu;
    integrated_gpu.features.sampler_anisotropy = true;
    integrated_gpu.api_version = vk::ApiVersion14;

    auto discrete_gpu = mock_physical_device();
    discrete_gpu.type = vk::PhysicalDeviceType::eDiscreteGpu;
    discrete_gpu.features.sampler_anisotropy = false;
    discrete_gpu.api_version = vk::ApiVersion13;

    PhysicalDeviceRequests const requests {
        .features = {
            .required = { },
            .optional = {
                .sampler_anisotropy = true,
            },
        },
    };

    std::array const devices { integrated_gpu, discrete_gpu };

    auto const result = select_physical_device(devices, requests, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 1U);
    EXPECT_FALSE(result->plan.features.sampler_anisotropy);
    EXPECT_EQ(result->plan.api_version, vk::ApiVersion13);
}

TEST(PhysicalDeviceSelectionTests, PrefersSuitableIntegratedGpuOverUnsuitableDiscreteGpu)
{
    auto discrete_gpu = mock_presentable_physical_device();
    discrete_gpu.type = vk::PhysicalDeviceType::eDiscreteGpu;
    discrete_gpu.presentation->queue_support[0] = vk::False;

    auto integrated_gpu = mock_presentable_physical_device();
    integrated_gpu.type = vk::PhysicalDeviceType::eIntegratedGpu;

    std::array const devices { discrete_gpu, integrated_gpu };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14, true);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->index, 1U);
}

TEST(PhysicalDeviceSelectionTests, RejectsAllNonPresentableDevices)
{
    auto const device_a = mock_physical_device();

    auto device_b = mock_presentable_physical_device();
    device_b.presentation->queue_support[0] = vk::False;

    std::array const devices {
        device_a,
        device_b,
    };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14, true);

    EXPECT_FALSE(result.has_value());
}

TEST(PhysicalDeviceSelectionTests, PreservesSelectedPresentationQueueFamilies)
{
    auto const device_a = mock_physical_device();

    auto device_b = mock_presentable_physical_device();

    device_b.queue_families = {
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eCompute,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
    };

    device_b.presentation->queue_support = {
        vk::True,
        vk::False,
        vk::False,
    };

    std::array const devices {
        device_a,
        device_b,
    };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14, true);

    ASSERT_TRUE(result.has_value());
    ASSERT_TRUE(result->plan.present_queue_family_index.has_value());

    EXPECT_EQ(result->index, 1U);
    EXPECT_EQ(result->plan.graphics_queue_family_index, 2U);
    EXPECT_EQ(*result->plan.present_queue_family_index, 0U);
}

TEST(PhysicalDeviceSelectionTests, PreservesHeadlessDeviceSelection)
{
    auto discrete_gpu = mock_physical_device();
    discrete_gpu.type = vk::PhysicalDeviceType::eDiscreteGpu;

    auto integrated_gpu = mock_presentable_physical_device();
    integrated_gpu.type = vk::PhysicalDeviceType::eIntegratedGpu;

    std::array const devices {
        discrete_gpu,
        integrated_gpu,
    };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->index, 0U);
    EXPECT_EQ(result->plan.graphics_queue_family_index, 0U);
    EXPECT_FALSE(result->plan.present_queue_family_index.has_value());
}

} // namespace cb::vulkan