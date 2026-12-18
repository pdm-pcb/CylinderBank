#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"
#include "mock_physical_device.hpp"

#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST(PhysicalDeviceEvalTests, AcceptsSuitableDevice)
{
    auto const device = mock_physical_device();
    auto const result = evaluate_physical_device(
        device,
{ },
        vk::ApiVersion14
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->api_version, vk::ApiVersion14);
}

TEST(PhysicalDeviceEvalTests, LimitsDeviceToInstanceVersion)
{
    auto const device = mock_physical_device();
    auto const result = evaluate_physical_device(
        device,
{ },
        vk::ApiVersion13
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->api_version, vk::ApiVersion13);
}

TEST(PhsyicalDeviceEvalTests, RejectsOldCards)
{
    auto device = mock_physical_device();
    device.api_version = vk::ApiVersion12;

    auto const result = evaluate_physical_device(
        device,
{ },
        vk::ApiVersion14
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(
        result.error(),
        PhysicalDeviceRejection::UnsupportedApiVersion
    );
}

TEST(PhysicalDeviceEvalTests, RejectsMissingGraphicsQueue)
{
    auto device = mock_physical_device();
    device.queue_families[0].queueFlags = vk::QueueFlagBits::eCompute;

    auto const result = evaluate_physical_device(
        device,
        { },
        vk::ApiVersion14
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceRejection::MissingGraphicsQueue);
}

TEST(PhysicalDeviceEvalTests, AcceptsNonzeroGraphicsQueueFamilyIndex)
{
    auto device = mock_physical_device();
    device.queue_families = {
        {
            .queueFlags = vk::QueueFlagBits::eCompute,
            .queueCount = 1U
        },
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U
        },
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U
        },
    };

    auto const result = evaluate_physical_device(
        device,
        { },
        vk::ApiVersion14
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->graphics_queue_family_index, 2U);
}

TEST(PhysicalDeviceEvalTests, RejectsMissingRequiredFeatures)
{
    auto device = mock_physical_device();
    device.features.dynamic_rendering = false;

    auto const result = evaluate_physical_device(
        device,
        { },
        vk::ApiVersion14
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceRejection::MissingRequiredFeature);
}

TEST(PhysicalDeviceEvalTests, EnablesOptionalFeatures)
{
    auto device = mock_physical_device();
    device.features.sampler_anisotropy = true;

    PhysicalDeviceRequests const requirements {
        .features = {
            .required = { },
            .optional = { .sampler_anisotropy = true },
        },
    };

    auto const result = evaluate_physical_device(
        device,
        requirements,
        vk::ApiVersion14
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->features.sampler_anisotropy, true);
}

TEST(PhsyicalDeviceEvalTests, RejectsMissingRequiredExtensions)
{
    auto const device = mock_physical_device();

    PhysicalDeviceRequests const requirements {
        .extensions = {
            .required = { "VK_EXT_A" },
            .optional = { },
        },
    };

    auto const result = evaluate_physical_device(
        device,
        requirements,
        vk::ApiVersion14
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceRejection::MissingRequiredExtension);
}

TEST(PhysicalDeviceEvalTests, EnablesAvailableExtensions)
{
    auto device = mock_physical_device();
    device.extensions = { "VK_EXT_A", "VK_EXT_B" };

    PhysicalDeviceRequests const requirements {
        .extensions = {
            .required = { "VK_EXT_A" },
            .optional = { "VK_EXT_B" },
        },
    };

    auto const result = evaluate_physical_device(
        device,
        requirements,
        vk::ApiVersion14
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->extensions.size(), 2U);
}

TEST(PhysicalDeviceEvalTests, SkipsUnavailableOptionalExtensions)
{
    auto device = mock_physical_device();
    device.extensions = { "VK_EXT_A" };

    PhysicalDeviceRequests const requirements {
        .extensions = {
            .required = { "VK_EXT_A" },
            .optional = { "VK_EXT_B" },
        },
    };

    auto const result = evaluate_physical_device(
        device,
        requirements,
        vk::ApiVersion14
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->extensions.size(), 1U);
}

} // namespace cb::vulkan