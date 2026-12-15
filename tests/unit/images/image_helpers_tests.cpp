#include "CylinderBank/vulkan/images/image_helpers.hpp"
#include "CylinderBank/vulkan/images/ImageDesc.hpp"
#include "mock_resource_handle.hpp"

#include <gtest/gtest.h>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST(ImageHelpersTests, AcceptsValidDescription)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
    };

    EXPECT_NO_THROW(validate_image_desc(desc));
}

TEST(ImageHelpersTests, RejectsZeroWidthOrHeight)
{
    ImageDesc desc {
        .extent = { .width = 0U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
    };

    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);

    desc.extent = vk::Extent2D { .width = 256U, .height = 0U };
    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);

    desc.extent = vk::Extent2D { .width = 0U, .height = 0U };
    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);
}

TEST(ImageHelpersTests, RejectsUndefinedFormat)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .usage = vk::ImageUsageFlagBits::eSampled,
    };

    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);
}

TEST(ImageHelpersTests, RejectsEmptyUsageFlags)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
    };

    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);
}

TEST(ImageHelpersTests, RejectsZeroMipLevels)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 0U,
    };

    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);
}

TEST(ImageHelpersTests, RejectsZeroArrayLayers)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .array_layers = 0U,
    };

    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);
}

TEST(ImageHelpersTests, HandlesValidAndInvalidMipLevels)
{
    ImageDesc desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
    };

    desc.mip_levels = 9U;
    EXPECT_NO_THROW(validate_image_desc(desc));

    desc.mip_levels = 10U;
    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);
}

TEST(ImageHelpersTests, CalculatesMaxMipLevels)
{
    struct TestCase
    {
        vk::Extent2D extent { };
        std::uint32_t expected { 0U };
    };

    std::array constexpr cases {
        TestCase { .extent = { .width = 1U,    .height = 1U },    .expected = 1U },
        TestCase { .extent = { .width = 2U,    .height = 2U },    .expected = 2U },
        TestCase { .extent = { .width = 4U,    .height = 4U },    .expected = 3U },
        TestCase { .extent = { .width = 8U,    .height = 8U },    .expected = 4U },
        TestCase { .extent = { .width = 256U,  .height = 256U },  .expected = 9U },
        TestCase { .extent = { .width = 1920U, .height = 1080U }, .expected = 11U },
        TestCase { .extent = { .width = 300U,  .height = 100U },  .expected = 9U },
        TestCase { .extent = { .width = 1U,    .height = 256U },  .expected = 9U },
        TestCase { .extent = { .width = 0U,    .height = 256U },  .expected = 0U },
        TestCase { .extent = { .width = 256U,  .height = 0U },    .expected = 0U },
        TestCase { .extent = { .width = 0U,    .height = 0U },    .expected = 0U },
    };

    for(auto const &test_case : cases)
    {
        EXPECT_EQ(
            max_mip_levels(test_case.extent),
            test_case.expected
        ) << test_case.extent.width
          << "x"
          << test_case.extent.height;
    }
}

TEST(ImageCreateInfoTests, RejectsInvalidDescription)
{
    ImageDesc const invalid_desc {
        .extent = { .width = 0U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
    };

    EXPECT_THROW(static_cast<void>(make_image_create_info(invalid_desc)), std::invalid_argument);
}

TEST(ImageHelpersTests, PreservesImageDescription)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 128U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst,
        .mip_levels = 4U,
        .array_layers = 2U,
    };

    auto const create_info = make_image_create_info(desc);

    EXPECT_EQ(create_info.extent.height, desc.extent.height);
    EXPECT_EQ(create_info.extent.width,  desc.extent.width);
    EXPECT_EQ(create_info.extent.depth,  1U);
    EXPECT_EQ(create_info.format,        desc.format);
    EXPECT_EQ(create_info.usage,         desc.usage);
    EXPECT_EQ(create_info.mipLevels,     desc.mip_levels);
    EXPECT_EQ(create_info.arrayLayers,   desc.array_layers);
}

TEST(ImageCreateInfoTests, UsesExpectedDefaults)
{
    ImageDesc const desc {
        .extent = { .width = 64U, .height = 64U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
    };

    auto const create_info = make_image_create_info(desc);

    EXPECT_EQ(create_info.imageType, vk::ImageType::e2D);
    EXPECT_EQ(create_info.tiling, vk::ImageTiling::eOptimal);
    EXPECT_EQ(create_info.samples, vk::SampleCountFlagBits::e1);
    EXPECT_EQ(create_info.sharingMode, vk::SharingMode::eExclusive);
    EXPECT_EQ(create_info.initialLayout, vk::ImageLayout::eUndefined);
}

TEST(ImageHelpersTests, PreservesImageHandle)
{
    auto const image = mock_resource_handle<vk::Image>();
    ASSERT_TRUE(image);

    ImageDesc const desc {
        .extent = { .width = 64U, .height = 64U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
    };

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    auto const info = make_image_view_create_info(image, desc, range);
    EXPECT_EQ(info.image, image);
}

TEST(ImageHelpersTests, PreservesImageFormat)
{
    auto const image = mock_resource_handle<vk::Image>();
    ASSERT_TRUE(image);

    ImageDesc const desc {
        .extent = { .width = 64U, .height = 64U },
        .format = vk::Format::eD32Sfloat,
        .usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
    };

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eDepth,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    auto const info = make_image_view_create_info(image, desc, range);
    EXPECT_EQ(info.format, desc.format);
}

TEST(ImageHelpersTests, PreservesSubresourceRange)
{
    auto const image = mock_resource_handle<vk::Image>();
    ASSERT_TRUE(image);

    ImageDesc const desc {
        .extent = { .width = 64U, .height = 64U },
        .format = vk::Format::eD32Sfloat,
        .usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
        .mip_levels = 4U,
        .array_layers = 4U,
    };

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eDepth,
        .baseMipLevel = 1U,
        .levelCount = 2U,
        .baseArrayLayer = 2U,
        .layerCount = 1U,
    };

    auto const info = make_image_view_create_info(image, desc, range);

    EXPECT_EQ(info.subresourceRange.aspectMask,     range.aspectMask);
    EXPECT_EQ(info.subresourceRange.baseMipLevel,   range.baseMipLevel);
    EXPECT_EQ(info.subresourceRange.levelCount,     range.levelCount);
    EXPECT_EQ(info.subresourceRange.baseArrayLayer, range.baseArrayLayer);
    EXPECT_EQ(info.subresourceRange.layerCount,     range.layerCount);
}

TEST(ImageHelpersTests, Selects2DViewForSingleLayer)
{
    auto const image = mock_resource_handle<vk::Image>();
    ASSERT_TRUE(image);

    ImageDesc const desc {
        .extent = { .width = 64U, .height = 64U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .array_layers = 4U,
    };

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 2U,
        .layerCount = 1U,
    };

    auto const info = make_image_view_create_info(image, desc, range);
    EXPECT_EQ(info.viewType, vk::ImageViewType::e2D);
}

TEST(ImageHelpersTests, Selects2DArrayViewForMultipleLayers)
{
    auto const image = mock_resource_handle<vk::Image>();
    ASSERT_TRUE(image);

    ImageDesc const desc {
        .extent = { .width = 64U, .height = 64U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .array_layers = 4U,
    };

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 2U,
        .layerCount = 2U,
    };

    auto const info = make_image_view_create_info(image, desc, range);
    EXPECT_EQ(info.viewType, vk::ImageViewType::e2DArray);
}

TEST(ImageHelpersTests, RejectsInvalidSubresourceRange)
{
    auto const image = mock_resource_handle<vk::Image>();
    ASSERT_TRUE(image);

    ImageDesc const desc {
        .extent = { .width = 64U, .height = 64U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
    };

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 1U,
        .levelCount = 1U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    EXPECT_THROW(static_cast<void>(make_image_view_create_info(image, desc, range)),
                 std::invalid_argument);
}

} // namespace cb::vulkan