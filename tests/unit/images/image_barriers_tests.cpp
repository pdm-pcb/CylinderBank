#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "mock_resource_handle.hpp"

#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

static_assert(noexcept(make_image_barrier(vk::Image { }, { }, { }, { })));
static_assert(noexcept(record_image_barrier(vk::CommandBuffer { }, { })));

TEST(ImageBarriersTests, TransitionsUndefinedToCopyDestination)
{
    auto const image = mock_resource_handle<vk::Image>();
    ASSERT_TRUE(image);

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    auto const barrier = make_image_barrier(
        image,
        range,
        {
            .layout = vk::ImageLayout::eUndefined,
            .stages = vk::PipelineStageFlagBits2::eNone,
            .accesses = vk::AccessFlagBits2::eNone,
        },
        {
            .layout = vk::ImageLayout::eTransferDstOptimal,
            .stages = vk::PipelineStageFlagBits2::eCopy,
            .accesses = vk::AccessFlagBits2::eTransferWrite,
        }
    );

    EXPECT_EQ(barrier.image, image);

    EXPECT_EQ(barrier.oldLayout, vk::ImageLayout::eUndefined);
    EXPECT_EQ(barrier.newLayout, vk::ImageLayout::eTransferDstOptimal);

    EXPECT_FALSE(barrier.srcStageMask);
    EXPECT_FALSE(barrier.srcAccessMask);

    EXPECT_EQ(barrier.dstStageMask, vk::PipelineStageFlagBits2::eCopy);
    EXPECT_EQ(barrier.dstAccessMask, vk::AccessFlagBits2::eTransferWrite);

    EXPECT_EQ(barrier.srcQueueFamilyIndex, vk::QueueFamilyIgnored);
    EXPECT_EQ(barrier.dstQueueFamilyIndex, vk::QueueFamilyIgnored);

    EXPECT_EQ(barrier.subresourceRange, range);
}

TEST(ImageBarriersTests, CopyDestinationBecomesCopySource)
{
    auto const image = mock_resource_handle<vk::Image>();
    ASSERT_TRUE(image);

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eDepth,
        .baseMipLevel = 1U,
        .levelCount = 2U,
        .baseArrayLayer = 3U,
        .layerCount = 4U,
    };

    auto const barrier = make_image_barrier(
        image,
        range,
        {
            .layout = vk::ImageLayout::eTransferDstOptimal,
            .stages = vk::PipelineStageFlagBits2::eCopy,
            .accesses = vk::AccessFlagBits2::eTransferWrite,
        },
        {
            .layout = vk::ImageLayout::eTransferSrcOptimal,
            .stages = vk::PipelineStageFlagBits2::eCopy,
            .accesses = vk::AccessFlagBits2::eTransferRead,
        }
    );

    EXPECT_EQ(barrier.image, image);

    EXPECT_EQ(barrier.oldLayout, vk::ImageLayout::eTransferDstOptimal);
    EXPECT_EQ(barrier.newLayout, vk::ImageLayout::eTransferSrcOptimal);

    EXPECT_EQ(barrier.srcStageMask, vk::PipelineStageFlagBits2::eCopy);
    EXPECT_EQ(barrier.srcAccessMask, vk::AccessFlagBits2::eTransferWrite);

    EXPECT_EQ(barrier.dstStageMask, vk::PipelineStageFlagBits2::eCopy);
    EXPECT_EQ(barrier.dstAccessMask, vk::AccessFlagBits2::eTransferRead);

    EXPECT_EQ(barrier.srcQueueFamilyIndex, vk::QueueFamilyIgnored);
    EXPECT_EQ(barrier.dstQueueFamilyIndex, vk::QueueFamilyIgnored);

    EXPECT_EQ(barrier.subresourceRange, range);
}

TEST(ImageBarriersTests, CopyDestinationBecomesShaderReadable)
{
    auto const image = mock_resource_handle<vk::Image>();
    ASSERT_TRUE(image);

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 4U,
        .levelCount = 3U,
        .baseArrayLayer = 2U,
        .layerCount = 1U,
    };

    auto const barrier = make_image_barrier(
        image,
        range,
        {
            .layout = vk::ImageLayout::eTransferDstOptimal,
            .stages = vk::PipelineStageFlagBits2::eCopy,
            .accesses = vk::AccessFlagBits2::eTransferWrite,
        },
        {
            .layout = vk::ImageLayout::eShaderReadOnlyOptimal,
            .stages = vk::PipelineStageFlagBits2::eFragmentShader,
            .accesses = vk::AccessFlagBits2::eShaderSampledRead,
        }
    );

    EXPECT_EQ(barrier.image, image);

    EXPECT_EQ(barrier.oldLayout, vk::ImageLayout::eTransferDstOptimal);
    EXPECT_EQ(barrier.newLayout, vk::ImageLayout::eShaderReadOnlyOptimal);

    EXPECT_EQ(barrier.srcStageMask, vk::PipelineStageFlagBits2::eCopy);
    EXPECT_EQ(barrier.srcAccessMask, vk::AccessFlagBits2::eTransferWrite);

    EXPECT_EQ(barrier.dstStageMask, vk::PipelineStageFlagBits2::eFragmentShader);
    EXPECT_EQ(barrier.dstAccessMask, vk::AccessFlagBits2::eShaderSampledRead);

    EXPECT_EQ(barrier.srcQueueFamilyIndex, vk::QueueFamilyIgnored);
    EXPECT_EQ(barrier.dstQueueFamilyIndex, vk::QueueFamilyIgnored);

    EXPECT_EQ(barrier.subresourceRange, range);
}

TEST(ImageBarriersTests, SynchronizesWithoutLayoutTransition)
{
    auto const image = mock_resource_handle<vk::Image>();
    ASSERT_TRUE(image);

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    auto const barrier = make_image_barrier(
        image,
        range,
        {
            .layout = vk::ImageLayout::eGeneral,
            .stages = vk::PipelineStageFlagBits2::eComputeShader,
            .accesses = vk::AccessFlagBits2::eShaderStorageWrite,
        },
        {
            .layout = vk::ImageLayout::eGeneral,
            .stages = vk::PipelineStageFlagBits2::eFragmentShader,
            .accesses = vk::AccessFlagBits2::eShaderSampledRead,
        }
    );

    EXPECT_EQ(barrier.image, image);

    EXPECT_EQ(barrier.oldLayout, vk::ImageLayout::eGeneral);
    EXPECT_EQ(barrier.newLayout, vk::ImageLayout::eGeneral);

    EXPECT_EQ(barrier.srcStageMask, vk::PipelineStageFlagBits2::eComputeShader);
    EXPECT_EQ(barrier.srcAccessMask, vk::AccessFlagBits2::eShaderStorageWrite);

    EXPECT_EQ(barrier.dstStageMask, vk::PipelineStageFlagBits2::eFragmentShader);
    EXPECT_EQ(barrier.dstAccessMask, vk::AccessFlagBits2::eShaderSampledRead);

    EXPECT_EQ(barrier.srcQueueFamilyIndex, vk::QueueFamilyIgnored);
    EXPECT_EQ(barrier.dstQueueFamilyIndex, vk::QueueFamilyIgnored);

    EXPECT_EQ(barrier.subresourceRange, range);
}

} // namespace cb::vulkan