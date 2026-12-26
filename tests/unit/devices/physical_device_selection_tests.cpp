#include "CylinderBank/vulkan/RequestedExtensions.hpp"
#include "CylinderBank/vulkan/api_version.hpp"
#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"
#include "CylinderBank/vulkan/devices/physical_device_features.hpp"
#include "CylinderBank/vulkan/devices/physical_device_selection.hpp"
#include "mock_physical_device.hpp"

#include <array>
#include <gtest/gtest.h>
#include <variant>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST(PhysicalDeviceSelectionTests, ReportsEmptyEnumeration)
{
    auto const result = select_physical_device({ }, { }, vk::ApiVersion14);

    EXPECT_FALSE(result.selected.has_value());
    EXPECT_TRUE(result.rejected.empty());
}

TEST(PhysicalDeviceSelectionTests, SelectsSuitableDevice)
{
    std::array const devices { mock_physical_device() };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.selected.has_value());
    EXPECT_EQ(result.selected->index, 0U);
    EXPECT_TRUE(result.rejected.empty());
}

TEST(PhysicalDeviceSelectionTests, PreservesRejectionOnSuccess)
{
    auto rejected_gpu = mock_physical_device();
    rejected_gpu.name = "Unsupported GPU";
    rejected_gpu.features.dynamic_rendering = false;

    auto accepted_gpu = mock_physical_device();
    accepted_gpu.name = "Supported GPU";
    accepted_gpu.type = vk::PhysicalDeviceType::eIntegratedGpu;

    std::array const devices {
        rejected_gpu,
        accepted_gpu,
    };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.selected.has_value());
    EXPECT_EQ(result.selected->index, 1U);

    ASSERT_EQ(result.rejected.size(), 1U);

    auto const &rejection = result.rejected.front();

    EXPECT_EQ(rejection.index, 0U);
    EXPECT_EQ(rejection.name, "Unsupported GPU");
    EXPECT_EQ(rejection.api_version, rejected_gpu.api_version);

    auto const *error =
        std::get_if<PhysicalDeviceFeatureError>(&rejection.error);

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, PhysicalDeviceFeatureError::DynamicRendering);
}

TEST(PhysicalDeviceSelectionTests, PreservesAllRejectedDevices)
{
    auto gpu_a = mock_physical_device();
    gpu_a.name = "GPU without dynamic rendering";
    gpu_a.features.dynamic_rendering = false;

    auto gpu_b = mock_physical_device();
    gpu_b.name = "GPU without synchronization2";
    gpu_b.api_version = vk::ApiVersion13;
    gpu_b.features.sync2 = false;

    auto gpu_c = mock_physical_device();
    gpu_c.name = "GPU with older API";
    gpu_c.api_version = vk::ApiVersion12;

    std::array const devices { gpu_a, gpu_b, gpu_c };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    EXPECT_FALSE(result.selected.has_value());
    ASSERT_EQ(result.rejected.size(), devices.size());

    auto const &rejection_a = result.rejected[0];
    auto const &rejection_b = result.rejected[1];
    auto const &rejection_c = result.rejected[2];

    EXPECT_EQ(rejection_a.index, 0U);
    EXPECT_EQ(rejection_a.name, gpu_a.name);
    EXPECT_EQ(rejection_a.api_version, gpu_a.api_version);

    EXPECT_EQ(rejection_b.index, 1U);
    EXPECT_EQ(rejection_b.name, gpu_b.name);
    EXPECT_EQ(rejection_b.api_version, gpu_b.api_version);

    EXPECT_EQ(rejection_c.index, 2U);
    EXPECT_EQ(rejection_c.name, gpu_c.name);
    EXPECT_EQ(rejection_c.api_version, gpu_c.api_version);

    auto const *error_a =
        std::get_if<PhysicalDeviceFeatureError>(&rejection_a.error);
    auto const *error_b =
        std::get_if<PhysicalDeviceFeatureError>(&rejection_b.error);
    auto const *error_c =
        std::get_if<ApiVersionError>(&rejection_c.error);

    ASSERT_NE(error_a, nullptr);
    ASSERT_NE(error_b, nullptr);
    ASSERT_NE(error_c, nullptr);

    EXPECT_EQ(*error_a, PhysicalDeviceFeatureError::DynamicRendering);
    EXPECT_EQ(*error_b, PhysicalDeviceFeatureError::Sync2);
    EXPECT_EQ(*error_c, ApiVersionError::UnsupportedVersion);
}

TEST(PhysicalDeviceSelectionTests, PreservesRejectionAfterFindingSuitableDevice)
{
    auto accepted_gpu = mock_physical_device();
    accepted_gpu.extensions = { "VK_EXT_A" };

    auto rejected_gpu = mock_physical_device();
    rejected_gpu.name = "GPU without required extension";
    rejected_gpu.api_version = vk::ApiVersion14;

    PhysicalDeviceRequests const requests {
        .extensions = {
            .required = { "VK_EXT_A" },
            .optional = { },
        },
    };

    std::array const devices { accepted_gpu, rejected_gpu };

    auto const result = select_physical_device(devices, requests, vk::ApiVersion13);

    ASSERT_TRUE(result.selected.has_value());
    EXPECT_EQ(result.selected->index, 0U);
    EXPECT_EQ(result.selected->plan.api_version, vk::ApiVersion13);

    ASSERT_EQ(result.rejected.size(), 1U);
    auto const &rejection = result.rejected.front();

    EXPECT_EQ(rejection.index, 1U);
    EXPECT_EQ(rejection.name, rejected_gpu.name);
    EXPECT_EQ(rejection.api_version, vk::ApiVersion14);

    auto const *error =
        std::get_if<ExtensionError>(&rejection.error);

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(error->missing_extension, "VK_EXT_A");
}

TEST(PhysicalDeviceSelectionTests, DistinguishesDevicesWithIdenticalNames)
{
    auto rejected_gpu = mock_physical_device();
    rejected_gpu.name = "Identical GPU";
    rejected_gpu.features.sync2 = false;

    auto accepted_gpu = mock_physical_device();
    accepted_gpu.name = rejected_gpu.name;

    std::array const devices {
        rejected_gpu,
        accepted_gpu,
        rejected_gpu,
    };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.selected.has_value());
    EXPECT_EQ(result.selected->index, 1U);

    ASSERT_EQ(result.rejected.size(), 2U);

    EXPECT_EQ(result.rejected[0].index, 0U);
    EXPECT_EQ(result.rejected[1].index, 2U);
    EXPECT_EQ(result.rejected[0].name, rejected_gpu.name);
    EXPECT_EQ(result.rejected[1].name, rejected_gpu.name);
}

TEST(PhysicalDeviceSelectionTests, PrefersDiscreteGPU)
{
    auto integrated_gpu = mock_physical_device();
    integrated_gpu.type = vk::PhysicalDeviceType::eIntegratedGpu;

    auto discrete_gpu = mock_physical_device();

    std::array const devices { integrated_gpu, discrete_gpu };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.selected.has_value());
    EXPECT_EQ(result.selected->index, 1U);
    EXPECT_TRUE(result.rejected.empty());
}

TEST(PhysicalDeviceSelectionTests, DoesNotReportLowerRankedDeviceAsRejected)
{
    auto integrated_gpu = mock_physical_device();
    integrated_gpu.type = vk::PhysicalDeviceType::eIntegratedGpu;

    auto discrete_gpu = mock_physical_device();
    discrete_gpu.type = vk::PhysicalDeviceType::eDiscreteGpu;

    auto cpu_device = mock_physical_device();
    cpu_device.type = vk::PhysicalDeviceType::eCpu;

    std::array const devices { integrated_gpu, discrete_gpu, cpu_device };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.selected.has_value());
    EXPECT_EQ(result.selected->index, 1U);
    EXPECT_TRUE(result.rejected.empty());
}

TEST(PhysicalDeviceSelectionTests, PrefersSuitableIntegratedGpuOverCpuDeviceWithNewerApi)
{
    auto cpu_device = mock_physical_device();
    cpu_device.type = vk::PhysicalDeviceType::eCpu;
    cpu_device.api_version = vk::ApiVersion14;

    auto integrated_gpu = mock_physical_device();
    integrated_gpu.type = vk::PhysicalDeviceType::eIntegratedGpu;
    integrated_gpu.api_version = vk::ApiVersion13;

    std::array const devices { cpu_device, integrated_gpu };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.selected.has_value());
    EXPECT_EQ(result.selected->index, 1U);
    EXPECT_EQ(result.selected->plan.api_version, vk::ApiVersion13);
    EXPECT_TRUE(result.rejected.empty());
}

TEST(PhysicalDeviceSelectionTests, PrefersHigherApiVersion)
{
    auto older_gpu = mock_physical_device();
    older_gpu.api_version = vk::ApiVersion13;

    auto newer_gpu = mock_physical_device();

    std::array const devices { older_gpu, newer_gpu };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.selected.has_value());
    EXPECT_EQ(result.selected->index, 1U);
    EXPECT_TRUE(result.rejected.empty());
}

TEST(PhysicalDeviceSelectionTests, PrefersFirstEquivalentDevice)
{
    std::array const devices {
        mock_physical_device(),
        mock_physical_device(),
    };

    auto const result = select_physical_device(devices, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.selected.has_value());
    EXPECT_EQ(result.selected->index, 0U);
    EXPECT_TRUE(result.rejected.empty());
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

    ASSERT_TRUE(result.selected.has_value());
    EXPECT_EQ(result.selected->index, 1U);
    EXPECT_FALSE(result.selected->plan.features.sampler_anisotropy);
    EXPECT_EQ(result.selected->plan.api_version, vk::ApiVersion13);
    EXPECT_TRUE(result.rejected.empty());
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

    ASSERT_TRUE(result.selected.has_value());
    EXPECT_EQ(result.selected->index, 1U);
    ASSERT_EQ(result.rejected.size(), 1U);
    EXPECT_EQ(result.rejected.front().index, 0U);

    auto const *error =
        std::get_if<PhysicalDeviceRejection>(&result.rejected.front().error);

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, PhysicalDeviceRejection::MissingPresentQueue);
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

    EXPECT_FALSE(result.selected.has_value());
    ASSERT_EQ(result.rejected.size(), 2U);

    EXPECT_EQ(result.rejected[0].index, 0U);
    EXPECT_EQ(result.rejected[1].index, 1U);

    auto const *error_a =
        std::get_if<PhysicalDeviceRejection>(&result.rejected[0].error);
    auto const *error_b =
        std::get_if<PhysicalDeviceRejection>(&result.rejected[1].error);

    ASSERT_NE(error_a, nullptr);
    ASSERT_NE(error_b, nullptr);
    EXPECT_EQ(*error_a, PhysicalDeviceRejection::MissingPresentationCapabilities);
    EXPECT_EQ(*error_b, PhysicalDeviceRejection::MissingPresentQueue);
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

    ASSERT_TRUE(result.selected.has_value());
    ASSERT_TRUE(result.selected->plan.present_queue_family_index.has_value());

    EXPECT_EQ(result.selected->index, 1U);
    EXPECT_EQ(result.selected->plan.graphics_queue_family_index, 2U);
    EXPECT_EQ(*result.selected->plan.present_queue_family_index, 0U);
    ASSERT_EQ(result.rejected.size(), 1U);
    EXPECT_EQ(result.rejected.front().index, 0U);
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

    ASSERT_TRUE(result.selected.has_value());

    EXPECT_EQ(result.selected->index, 0U);
    EXPECT_EQ(result.selected->plan.graphics_queue_family_index, 0U);
    EXPECT_FALSE(result.selected->plan.present_queue_family_index.has_value());
    EXPECT_TRUE(result.rejected.empty());
}

} // namespace cb::vulkan