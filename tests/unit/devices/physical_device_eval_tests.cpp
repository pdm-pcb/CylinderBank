#include "CylinderBank/vulkan/RequestedExtensions.hpp"
#include "CylinderBank/vulkan/api_version.hpp"
#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"
#include "CylinderBank/vulkan/devices/physical_device_features.hpp"
#include "mock_physical_device.hpp"

#include <algorithm>
#include <gtest/gtest.h>
#include <stdexcept>
#include <variant>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST(PhysicalDeviceEvalTests, AcceptsSuitableDevice)
{
    auto const device = mock_physical_device();
    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->api_version, vk::ApiVersion14);
}

TEST(PhysicalDeviceEvalTests, LimitsDeviceToInstanceVersion)
{
    auto const device = mock_physical_device();
    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion13);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->api_version, vk::ApiVersion13);
}

TEST(PhysicalDeviceEvalTests, PreservesUnsupportedVersionError)
{
    auto device = mock_physical_device();
    device.api_version = vk::ApiVersion12;

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<ApiVersionError>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, ApiVersionError::UnsupportedVersion);
}

TEST(PhysicalDeviceEvalTests, PreservesUnsupportedVariantError)
{
    auto device = mock_physical_device();
    device.api_version = vk::makeApiVersion(1U, 1U, 4U, 0U);

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<ApiVersionError>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, ApiVersionError::UnsupportedVariant);
}

TEST(PhysicalDeviceEvalTests, RejectsMissingGraphicsQueue)
{
    auto device = mock_physical_device();
    device.queue_families[0].queueFlags = vk::QueueFlagBits::eCompute;

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<PhysicalDeviceRejection>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, PhysicalDeviceRejection::MissingGraphicsQueue);
}

TEST(PhysicalDeviceEvalTests, AcceptsNonzeroGraphicsQueueFamilyIndex)
{
    auto device = mock_physical_device();
    device.queue_families = {
        { .queueFlags = vk::QueueFlagBits::eCompute, .queueCount = 1U },
        { .queueFlags = vk::QueueFlagBits::eTransfer, .queueCount = 1U },
        { .queueFlags = vk::QueueFlagBits::eGraphics, .queueCount = 1U },
    };

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->graphics_queue_family_index, 2U);
}

TEST(PhysicalDeviceEvalTests, RejectsMissingRequiredFeatures)
{
    auto device = mock_physical_device();
    device.features.dynamic_rendering = false;

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<PhysicalDeviceFeatureError>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, PhysicalDeviceFeatureError::DynamicRendering);
}

TEST(PhysicalDeviceEvalTests, PreservesMissingSync2Error)
{
    auto device = mock_physical_device();
    device.features.sync2 = false;

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<PhysicalDeviceFeatureError>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, PhysicalDeviceFeatureError::Sync2);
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

    auto const result = evaluate_physical_device(device, requirements, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->features.sampler_anisotropy, true);
}

TEST(PhysicalDeviceEvalTests, AcceptsDeviceWithoutRequestedOptionalFeature)
{
    auto device = mock_physical_device();
    device.features.sampler_anisotropy = false;

    PhysicalDeviceRequests const requirements {
        .features = {
            .required = { },
            .optional = { .sampler_anisotropy = true },
        },
    };

    auto const result = evaluate_physical_device(device, requirements, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(result->features.sampler_anisotropy);
}

TEST(PhysicalDeviceEvalTests, PreservesMissingExtensionName)
{
    auto device = mock_physical_device();
    device.extensions = { "VK_EXT_A" };

    PhysicalDeviceRequests const requirements {
        .extensions = {
            .required = { "VK_EXT_A", "VK_EXT_B" },
            .optional = { },
        },
    };

    auto const result = evaluate_physical_device(device, requirements, vk::ApiVersion14);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<ExtensionError>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(error->missing_extension, "VK_EXT_B");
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

    auto const result = evaluate_physical_device(device, requirements, vk::ApiVersion14);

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

    auto const result = evaluate_physical_device(device, requirements, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->extensions.size(), 1U);
}

TEST(PhysicalDeviceEvalTests, AcceptsPresentableDevice)
{
    auto device = mock_presentable_physical_device();

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14, true);

    ASSERT_TRUE(result.has_value());
    ASSERT_TRUE(result->present_queue_family_index.has_value());

    EXPECT_EQ(result->graphics_queue_family_index, 0U);
    EXPECT_EQ(*result->present_queue_family_index, 0U);
    EXPECT_TRUE(std::ranges::contains(result->extensions, VK_KHR_SWAPCHAIN_EXTENSION_NAME));
}

TEST(PhysicalDeviceEvalTests, AcceptsHeadlessDevice)
{
    auto const device = mock_physical_device();

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->graphics_queue_family_index, 0U);
    EXPECT_FALSE(result->present_queue_family_index.has_value());
    EXPECT_FALSE(std::ranges::contains(result->extensions, VK_KHR_SWAPCHAIN_EXTENSION_NAME));
}

TEST(PhysicalDeviceEvalTests, IgnoresPresentationCapabilitiesWhenNotRequired)
{
    auto device = mock_presentable_physical_device();

    device.presentation->has_surface_formats = false;
    device.presentation->has_present_modes = false;

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14, false);

    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->graphics_queue_family_index, 0U);
    EXPECT_FALSE(result->present_queue_family_index.has_value());
    EXPECT_FALSE(std::ranges::contains(result->extensions, VK_KHR_SWAPCHAIN_EXTENSION_NAME));
}

TEST(PhysicalDeviceEvalTests, RejectsMissingPresentationCapabilities)
{
    auto device = mock_presentable_physical_device();

    device.presentation.reset();

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14, true);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<PhysicalDeviceRejection>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, PhysicalDeviceRejection::MissingPresentationCapabilities);
}

TEST(PhysicalDeviceEvalTests, RejectsPresentableDeviceWithoutGraphicsQueue)
{
    auto device = mock_presentable_physical_device();

    device.queue_families[0].queueFlags = vk::QueueFlagBits::eTransfer;

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14, true);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<PhysicalDeviceRejection>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, PhysicalDeviceRejection::MissingGraphicsQueue);
}

TEST(PhysicalDeviceEvalTests, RejectsMissingPresentQueue)
{
    auto device = mock_presentable_physical_device();

    device.presentation->queue_support[0] = vk::False;

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14, true);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<PhysicalDeviceRejection>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, PhysicalDeviceRejection::MissingPresentQueue);
}

TEST(PhysicalDeviceEvalTests, PreservesMissingSwapchainExtensionName)
{
    auto device = mock_presentable_physical_device();

    device.extensions.clear();

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14, true);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<ExtensionError>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(error->missing_extension, VK_KHR_SWAPCHAIN_EXTENSION_NAME);
}

TEST(PhysicalDeviceEvalTests, RejectsMissingSurfaceFormats)
{
    auto device = mock_presentable_physical_device();

    device.presentation->has_surface_formats = false;

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14, true);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<PhysicalDeviceRejection>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, PhysicalDeviceRejection::MissingSurfaceFormats);
}

TEST(PhysicalDeviceEvalTests, RejectsMissingPresentModes)
{
    auto device = mock_presentable_physical_device();

    device.presentation->has_present_modes = false;

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14, true);

    ASSERT_FALSE(result.has_value());
    auto const *error = std::get_if<PhysicalDeviceRejection>(&result.error());

    ASSERT_NE(error, nullptr);
    EXPECT_EQ(*error, PhysicalDeviceRejection::MissingPresentModes);
}

TEST(PhysicalDeviceEvalTests, AcceptsSeparateGraphicsAndPresentQueues)
{
    auto device = mock_presentable_physical_device();

    device.queue_families = {
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
    };

    device.presentation->queue_support = {
        vk::True,
        vk::False,
    };

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14, true);

    ASSERT_TRUE(result.has_value());
    ASSERT_TRUE(result->present_queue_family_index.has_value());

    EXPECT_EQ(result->graphics_queue_family_index, 1U);
    EXPECT_EQ(*result->present_queue_family_index, 0U);
}

TEST(PhysicalDeviceEvalTests, RejectsMismatchedPresentationSupportCount)
{
    auto device = mock_presentable_physical_device();

    device.presentation->queue_support.emplace_back(vk::False);

    EXPECT_THROW(static_cast<void>(evaluate_physical_device(device, { }, vk::ApiVersion14, true)),
                 std::invalid_argument);
}

TEST(PhysicalDeviceEvalTests, PrefersLaterCombinedQueueFamily)
{
    auto device = mock_presentable_physical_device();

    device.queue_families = {
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
    };

    device.presentation->queue_support = {
        vk::False,
        vk::True,
    };

    auto const result = evaluate_physical_device(device, { }, vk::ApiVersion14, true);

    ASSERT_TRUE(result.has_value());
    ASSERT_TRUE(result->present_queue_family_index.has_value());

    EXPECT_EQ(result->graphics_queue_family_index, 1U);
    EXPECT_EQ(*result->present_queue_family_index, 1U);
}

} // namespace cb::vulkan