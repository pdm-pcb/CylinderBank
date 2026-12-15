#include <gtest/gtest.h>

#include "CylinderBank/vulkan/images/image_helpers.hpp"

namespace cb::vulkan
{

TEST(ImageDescTests, AcceptsValidDescription)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
    };

    EXPECT_NO_THROW(validate_image_desc(desc));
}

TEST(ImageDescTests, RejectsZeroWidthOrHeight)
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

TEST(ImageDescTests, RejectsUndefinedFormat)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .usage = vk::ImageUsageFlagBits::eSampled,
    };

    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);
}

TEST(ImageDescTests, RejectsEmptyUsageFlags)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
    };

    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);
}

TEST(ImageDescTests, RejectsZeroMipLevels)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 0U,
    };

    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);
}

TEST(ImageDescTests, RejectsZeroArrayLayers)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .array_layers = 0U,
    };

    EXPECT_THROW(validate_image_desc(desc), std::invalid_argument);
}

TEST(ImageDescTests, HandlesValidAndInvalidMipLevels)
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

TEST(ImageDescTests, CalculatesMaxMipLevels)
{
    struct TestCase
    {
        vk::Extent2D extent { };
        std::uint32_t expected { 0U };
    };

    std::array constexpr cases {
        TestCase { .extent = { 1U, 1U },  .expected = 1U },
        TestCase { .extent = { 2U, 2U },  .expected = 2U },
        TestCase { .extent = { 4U, 4U },  .expected = 3U },
        TestCase { .extent = { 8U, 8U },  .expected = 4U },
        TestCase { .extent = { 256U, 256U },  .expected = 9U },
        TestCase { .extent = { 1920U, 1080U }, .expected = 11U },
        TestCase { .extent = { 300U, 100U },  .expected = 9U },
        TestCase { .extent = { 1U, 256U },  .expected = 9U },
        TestCase { .extent = { 0U, 256U },  .expected = 0U },
        TestCase { .extent = { 256U, 0U },  .expected = 0U },
        TestCase { .extent = { 0U, 0U },  .expected = 0U },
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

TEST(ImageDescTests, PreservesImageDescription)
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
    EXPECT_EQ(create_info.extent.width, desc.extent.width);
    EXPECT_EQ(create_info.extent.depth, 1U);
    EXPECT_EQ(create_info.format, desc.format);
    EXPECT_EQ(create_info.format, desc.format);
    EXPECT_EQ(create_info.mipLevels, desc.mip_levels);
    EXPECT_EQ(create_info.arrayLayers, desc.array_layers);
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

} // namespace cb::vulkan