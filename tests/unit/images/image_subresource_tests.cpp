#include "CylinderBank/vulkan/images/image_helpers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/images/ImageDesc.hpp"

#include <gtest/gtest.h>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{
TEST(ImageSubresourceTests, DescribesEntireRange)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 3U,
    };

    auto const range = full_subresource_range(desc, vk::ImageAspectFlagBits::eColor);

    EXPECT_EQ(range.aspectMask, vk::ImageAspectFlagBits::eColor);
    EXPECT_EQ(range.baseMipLevel, 0U);
    EXPECT_EQ(range.levelCount, 5U);
    EXPECT_EQ(range.baseArrayLayer, 0U);
    EXPECT_EQ(range.layerCount, 3U);

    EXPECT_NO_THROW(validate_subresource_range(desc, range));
}

TEST(ImageResourceSubtests, AcceptsPartialSubresourceRange)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 5U,
    };

    vk::ImageSubresourceRange range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 1U,
        .levelCount = 2U,
        .baseArrayLayer = 2U,
        .layerCount = 1U,
    };

    EXPECT_NO_THROW(validate_subresource_range(desc, range));
}

TEST(ImageResourceSubtests, AcceptsLastSubresource)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 3U,
    };

    vk::ImageSubresourceRange range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 4U,
        .levelCount = 1U,
        .baseArrayLayer = 2U,
        .layerCount = 1U,
    };

    EXPECT_NO_THROW(validate_subresource_range(desc, range));
}

TEST(ImageResourceSubtests, RejectsZeroLevelCount)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 5U,
    };

    vk::ImageSubresourceRange range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 1U,
        .levelCount = 0U,
        .baseArrayLayer = 2U,
        .layerCount = 3U,
    };

    EXPECT_THROW(validate_subresource_range(desc, range), std::invalid_argument);
}

TEST(ImageResourceSubtests, RejectsZeroLayerCount)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 5U,
    };

    vk::ImageSubresourceRange range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 1U,
        .levelCount = 4U,
        .baseArrayLayer = 2U,
        .layerCount = 0U,
    };

    EXPECT_THROW(validate_subresource_range(desc, range), std::invalid_argument);
}

TEST(ImageResourceSubtests, RejectsOutOfBoundsBaseMipLevel)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 5U,
    };

    vk::ImageSubresourceRange range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 5U,
        .levelCount = 1U,
        .baseArrayLayer = 1U,
        .layerCount = 1U,
    };

    EXPECT_THROW(validate_subresource_range(desc, range), std::invalid_argument);
}

TEST(ImageResourceSubtests, RejectsOutOfBoundsBaseArrayLayer)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 5U,
    };

    vk::ImageSubresourceRange range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 5U,
        .layerCount = 1U,
    };

    EXPECT_THROW(validate_subresource_range(desc, range), std::invalid_argument);
}

TEST(ImageResourceSubtests, RejectsExcessiveLevelCount)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 5U,
    };

    vk::ImageSubresourceRange range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 6U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    EXPECT_THROW(validate_subresource_range(desc, range), std::invalid_argument);
}

TEST(ImageResourceSubtests, RejectsExcessiveLayerCount)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 5U,
    };

    vk::ImageSubresourceRange range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 1U,
        .levelCount = 1U,
        .baseArrayLayer = 0U,
        .layerCount = 6U,
    };

    EXPECT_THROW(validate_subresource_range(desc, range), std::invalid_argument);
}

TEST(ImageResourceSubtests, RejectsOverflowingMipRange)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 5U,
    };

    vk::ImageSubresourceRange range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 2U,
        .levelCount = std::numeric_limits<std::uint32_t>::max() - 1U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    EXPECT_THROW(validate_subresource_range(desc, range), std::invalid_argument);
}

TEST(ImageResourceSubtests, RejectsOverflowingLayerRange)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 5U,
    };

    vk::ImageSubresourceRange range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0u,
        .levelCount = 1U,
        .baseArrayLayer = 2U,
        .layerCount = std::numeric_limits<std::uint32_t>::max() - 1U,
    };

    EXPECT_THROW(validate_subresource_range(desc, range), std::invalid_argument);
}

TEST(ImageResourceSubtests, RejectsEmptyAspectMask)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
        .mip_levels = 5U,
        .array_layers = 5U,
    };

    vk::ImageSubresourceRange range {
        .aspectMask { 0U },
        .baseMipLevel = 1U,
        .levelCount = 2U,
        .baseArrayLayer = 2U,
        .layerCount = 1U,
    };

    EXPECT_THROW(validate_subresource_range(desc, range), std::invalid_argument);
}

} // namespace cb::vulkan