#include <gtest/gtest.h>

#include "make_physical_device.hpp"

namespace cb::vulkan
{

TEST(PhysicalDeviceEvalTests, AcceptsSuitableDevice)
{
    auto const device = make_physical_device();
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
    auto const device = make_physical_device();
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
    auto device = make_physical_device();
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
    auto device = make_physical_device();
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
    auto device = make_physical_device();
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
    auto device = make_physical_device();
    device.features.dynamic_rendering = false;

    auto const result = evaluate_physical_device(
        device,
        { },
        vk::ApiVersion14
    );

    EXPECT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceRejection::MissingRequiredFeature);
}

TEST(PhysicalDeviceEvalTests, EnablesRequiredFeaturesEvenWhenDisabled)
{
    auto device = make_physical_device();
}

TEST(PhysicalDeviceEvalTests, EnablesOptionalFeatures)
{
    auto device = make_physical_device();
    device.features.sampler_anisotropy = true;

    PhysicalDeviceRequirements const requirements {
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
    auto const device = make_physical_device();

    PhysicalDeviceRequirements const requirements {
        .extensions = {
            .required = { "VK_EXT_A" },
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
    auto device = make_physical_device();
    device.extensions = { "VK_EXT_A", "VK_EXT_B" };

    PhysicalDeviceRequirements const requirements {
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
    auto device = make_physical_device();
    device.extensions = { "VK_EXT_A" };

    PhysicalDeviceRequirements const requirements {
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