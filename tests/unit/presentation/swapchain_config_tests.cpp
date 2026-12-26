#include "CylinderBank/vulkan/presentation/swapchain_config.hpp"
#include "mock_presentation_helpers.hpp"

#include <array>
#include <cstdint>
#include <gtest/gtest.h>
#include <limits>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

// ===============================================================================================
// Surface format selection
// ===============================================================================================

TEST(SwapchainConfigTests, PrefersBgraSrgb)
{
    auto const capabilities = mock_surface_capabilities();
    auto formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    // An equally usable sRGB format precedes our preferred channel ordering.
    formats.insert(formats.begin(),
        vk::SurfaceFormatKHR {
            .format = vk::Format::eR8G8B8A8Srgb,
            .colorSpace = vk::ColorSpaceKHR::eSrgbNonlinear,
        }
    );

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U });

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->surface_format, formats.back());
}

TEST(SwapchainConfigTests, SelectsRgbaSrgbWhenBgraUnavailable)
{
    auto const capabilities = mock_surface_capabilities();
    auto const modes = mock_present_modes();

    std::array const formats {
        vk::SurfaceFormatKHR {
            .format = vk::Format::eR8G8B8A8Unorm,
            .colorSpace = vk::ColorSpaceKHR::eSrgbNonlinear,
        },
        vk::SurfaceFormatKHR {
            .format = vk::Format::eR8G8B8A8Srgb,
            .colorSpace = vk::ColorSpaceKHR::eSrgbNonlinear,
        },
    };

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U });

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->surface_format, formats[1]);
}

TEST(SwapchainConfigTests, PrefersSrgbNonlinearFallback)
{
    auto const capabilities = mock_surface_capabilities();
    auto const modes = mock_present_modes();

    std::array const formats {
        vk::SurfaceFormatKHR {
            .format = vk::Format::eA2B10G10R10UnormPack32,
            .colorSpace = vk::ColorSpaceKHR::eDisplayP3NonlinearEXT,
        },
        vk::SurfaceFormatKHR {
            .format = vk::Format::eA2B10G10R10UnormPack32,
            .colorSpace = vk::ColorSpaceKHR::eSrgbNonlinear,
        },
    };

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->surface_format, formats[1]);
}

TEST(SwapchainConfigTests, FallsBackToAdvertisedSurfaceFormat)
{
    auto const capabilities = mock_surface_capabilities();
    auto const modes = mock_present_modes();

    std::array const formats {
        vk::SurfaceFormatKHR {
            .format = vk::Format::eA2B10G10R10UnormPack32,
            .colorSpace = vk::ColorSpaceKHR::eDisplayP3NonlinearEXT,
        },
    };

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->surface_format, formats.front());
}

TEST(SwapchainConfigTests, PreservesFormatColorSpacePair)
{
    auto const capabilities = mock_surface_capabilities();
    auto const modes = mock_present_modes();

    // The preferred format exists, but not with the preferred color space.
    std::array const formats {
        vk::SurfaceFormatKHR {
            .format = vk::Format::eB8G8R8A8Srgb,
            .colorSpace = vk::ColorSpaceKHR::eDisplayP3NonlinearEXT,
        },
        vk::SurfaceFormatKHR {
            .format = vk::Format::eR8G8B8A8Srgb,
            .colorSpace = vk::ColorSpaceKHR::eSrgbNonlinear,
        },
    };

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->surface_format, formats[1]);
}

TEST(SwapchainConfigTests, RejectsEmptySurfaceFormats)
{
    auto const capabilities = mock_surface_capabilities();
    auto const modes = mock_present_modes();

    auto const config = choose_swapchain_config(
        capabilities,
        { },
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), SwapchainRejection::MissingSurfaceFormats);
}

// ===============================================================================================
// Extent selection
// ===============================================================================================

TEST(SwapchainConfigTests, PreservesSurfaceSpecifiedExtent)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    capabilities.currentExtent = vk::Extent2D { .width = 1024U, .height = 768U };

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->extent, capabilities.currentExtent);
}

TEST(SwapchainConfigTests, AcceptsSupportedRequestedExtent)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    auto constexpr undefined_extent = std::numeric_limits<std::uint32_t>::max();

    capabilities.currentExtent = vk::Extent2D {
        .width = undefined_extent,
        .height = undefined_extent,
    };
    capabilities.minImageExtent = vk::Extent2D { .width = 640U, .height = 480U };
    capabilities.maxImageExtent = vk::Extent2D { .width = 1920U, .height = 1080U };

    vk::Extent2D constexpr requested_extent { .width = 1280U, .height = 720U };

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        requested_extent
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->extent, requested_extent);
}

TEST(SwapchainConfigTests, ClampsRequestedExtent)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    auto constexpr undefined_extent = std::numeric_limits<std::uint32_t>::max();

    capabilities.currentExtent = vk::Extent2D {
        .width = undefined_extent,
        .height = undefined_extent,
    };
    capabilities.minImageExtent = vk::Extent2D { .width = 640U, .height = 480U };
    capabilities.maxImageExtent = vk::Extent2D { .width = 1920U, .height = 1080U };

    struct TestCase
    {
        vk::Extent2D requested;
        vk::Extent2D expected;
    };

    std::array constexpr cases {
        TestCase {
            .requested = { .width = 320U, .height = 2160U },
            .expected = { .width = 640U, .height = 1080U },
        },
        TestCase {
            .requested = { .width = 3840U, .height = 240U },
            .expected = { .width = 1920U, .height = 480U },
        },
    };

    for(auto const &test_case : cases)
    {
        SCOPED_TRACE(
            ::testing::Message() << "Requested extent: "
                                 << test_case.requested.width << " x "
                                 << test_case.requested.height
        );

        auto const config = choose_swapchain_config(
            capabilities,
            formats,
            modes,
            test_case.requested
        );

        ASSERT_TRUE(config.has_value());
        EXPECT_EQ(config->extent, test_case.expected);
    }
}

TEST(SwapchainConfigTests, RejectsZeroRequestedExtent)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    auto constexpr undefined_extent = std::numeric_limits<std::uint32_t>::max();

    capabilities.currentExtent = vk::Extent2D {
        .width = undefined_extent,
        .height = undefined_extent,
    };
    capabilities.minImageExtent = vk::Extent2D { .width = 1U, .height = 1U };

    std::array constexpr extents {
        vk::Extent2D { .width = 0U, .height = 720U },
        vk::Extent2D { .width = 1280U, .height = 0U },
        vk::Extent2D { .width = 0U, .height = 0U },
    };

    for(auto const extent : extents)
    {
        SCOPED_TRACE(
            ::testing::Message() << "Requested extent: "
                                 << extent.width << " x " << extent.height
        );

        auto const config =
            choose_swapchain_config(capabilities, formats, modes, extent);

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error(), SwapchainRejection::UnavailableExtent);
    }
}

TEST(SwapchainConfigTests, RejectsZeroSurfaceExtent)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    std::array constexpr extents {
        vk::Extent2D { .width = 0U, .height = 720U },
        vk::Extent2D { .width = 1280U, .height = 0U },
        vk::Extent2D { .width = 0U, .height = 0U },
    };

    for(auto const extent : extents)
    {
        SCOPED_TRACE(
            ::testing::Message() << "Surface extent: "
                                 << extent.width << " x " << extent.height
        );

        capabilities.currentExtent = extent;
        capabilities.minImageExtent = vk::Extent2D { .width = 0U, .height = 0U };
        capabilities.maxImageExtent = extent;

        auto const config = choose_swapchain_config(
            capabilities,
            formats,
            modes,
            { .width = 1280U, .height = 720U }
        );

        ASSERT_FALSE(config.has_value());
        EXPECT_EQ(config.error(), SwapchainRejection::UnavailableExtent);
    }
}

// ===============================================================================================
// Image count selection
// ===============================================================================================

TEST(SwapchainConfigTests, HandlesUnboundedMaximumImageCount)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    capabilities.minImageCount = 2U;
    capabilities.maxImageCount = 0U;

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->min_image_count, 3U);
}

TEST(SwapchainConfigTests, ClampsImageCountToMaximum)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    capabilities.minImageCount = 2U;
    capabilities.maxImageCount = 2U;

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->min_image_count, 2U);
}

TEST(SwapchainConfigTests, PrefersThreeImagesWhenSupported)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    capabilities.minImageCount = 2U;
    capabilities.maxImageCount = 4U;

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->min_image_count, 3U);
}

TEST(SwapchainConfigTests, HonorsMinimumImageCountWithUnboundedMaximum)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    capabilities.minImageCount = 4U;
    capabilities.maxImageCount = 0U;

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->min_image_count, 4U);
}

TEST(SwapchainConfigTests, HonorsMinimumImageCountWithFiniteMaximum)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    capabilities.minImageCount = 4U;
    capabilities.maxImageCount = 5U;

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->min_image_count, 4U);
}

// ===============================================================================================
// Present mode selection
// ===============================================================================================

TEST(SwapchainConfigTests, SelectsFifoPresentMode)
{
    auto const capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->present_mode, vk::PresentModeKHR::eFifo);
}

TEST(SwapchainConfigTests, RejectsMissingFifoPresentMode)
{
    auto const capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();

    std::array constexpr modes {
        vk::PresentModeKHR::eImmediate,
        vk::PresentModeKHR::eMailbox,
    };

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), SwapchainRejection::MissingFifoPresentMode);
}

// ===============================================================================================
// Composite alpha selection
// ===============================================================================================

TEST(SwapchainConfigTests, PrefersOpaqueCompositeAlpha)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    capabilities.supportedCompositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque
                                           | vk::CompositeAlphaFlagBitsKHR::ePreMultiplied
                                           | vk::CompositeAlphaFlagBitsKHR::ePostMultiplied;

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->composite_alpha, vk::CompositeAlphaFlagBitsKHR::eOpaque);
}

TEST(SwapchainConfigTests, FallsBackToSupportedCompositeAlpha)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    std::array constexpr alpha_modes {
        vk::CompositeAlphaFlagBitsKHR::ePreMultiplied,
        vk::CompositeAlphaFlagBitsKHR::ePostMultiplied,
        vk::CompositeAlphaFlagBitsKHR::eInherit,
    };

    // Do not impose a preference among nonopaque modes. Each must work
    // when it is the only available option.
    for(auto const alpha_mode : alpha_modes)
    {
        SCOPED_TRACE(static_cast<std::uint32_t>(alpha_mode));

        capabilities.supportedCompositeAlpha = alpha_mode;

        auto const config = choose_swapchain_config(
            capabilities,
            formats,
            modes,
            { .width = 1280U, .height = 720U }
        );

        ASSERT_TRUE(config.has_value());
        EXPECT_EQ(config->composite_alpha, alpha_mode);
    }

    capabilities.supportedCompositeAlpha = vk::CompositeAlphaFlagBitsKHR::ePreMultiplied
                                           | vk::CompositeAlphaFlagBitsKHR::ePostMultiplied;

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_TRUE(
        config->composite_alpha == vk::CompositeAlphaFlagBitsKHR::ePreMultiplied
        || config->composite_alpha == vk::CompositeAlphaFlagBitsKHR::ePostMultiplied
    );
}

TEST(SwapchainConfigTests, RejectsMissingCompositeAlphaMode)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    capabilities.supportedCompositeAlpha = vk::CompositeAlphaFlagsKHR { };

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), SwapchainRejection::MissingCompositeAlphaMode);
}

// ===============================================================================================
// Surface transformation
// ===============================================================================================

TEST(SwapchainConfigTests, PrefersIdentityTransform)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    capabilities.supportedTransforms = vk::SurfaceTransformFlagBitsKHR::eIdentity
                                       | vk::SurfaceTransformFlagBitsKHR::eRotate90;
    capabilities.currentTransform = vk::SurfaceTransformFlagBitsKHR::eRotate90;

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->pre_transform, vk::SurfaceTransformFlagBitsKHR::eIdentity);
}

TEST(SwapchainConfigTests, KeepsCurrentTransformWhenIdentityIsUnsupported)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    capabilities.supportedTransforms = vk::SurfaceTransformFlagBitsKHR::eRotate90;
    capabilities.currentTransform = vk::SurfaceTransformFlagBitsKHR::eRotate90;

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->pre_transform, capabilities.currentTransform);
}

// ===============================================================================================
// Image usage
// ===============================================================================================

TEST(SwapchainConfigTests, RejectsUnsupportedColorAttachmentUsage)
{
    auto capabilities = mock_surface_capabilities();
    auto const formats = mock_surface_formats();
    auto const modes = mock_present_modes();

    capabilities.supportedUsageFlags = vk::ImageUsageFlagBits::eTransferDst;

    auto const config = choose_swapchain_config(
        capabilities,
        formats,
        modes,
        { .width = 1280U, .height = 720U }
    );

    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), SwapchainRejection::UnsupportedColorAttachmentUsage);
}

} // namespace cb::vulkan
