#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"
#include "CylinderBank/vulkan/commands/record_and_wait.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"

#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>
#include <array>
#include <cstdint>
#include <span>
#include <algorithm>
#include <type_traits>

namespace cb::vulkan
{

TEST_F(ValidatedVulkanMemory, ClearsImageAndReadsBack)
{
    std::array<std::uint8_t, 16> constexpr expected {
        255U, 0U, 255U, 255U,
        255U, 0U, 255U, 255U,
        255U, 0U, 255U, 255U,
        255U, 0U, 255U, 255U,
    };

    Image const image {
        *_allocator,
        {
            .extent = { 2U, 2U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eTransferSrc
                   | vk::ImageUsageFlagBits::eTransferDst,
        },
    };

    Buffer const readback {
        *_allocator,
        {
            .size = std::as_bytes(std::span { expected }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    auto const range = full_subresource_range(image.description(),
                                            vk::ImageAspectFlagBits::eColor);

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            auto const pre_clear = make_image_barrier(
                image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .access = { },
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                }
            );

            record_image_barrier(cmd, pre_clear);

            vk::ClearColorValue constexpr clear_color {
                std::array<float, 4U> { { 1.0f, 0.0f, 1.0f, 1.0f } }
            };

            cmd.clearColorImage(
                image.handle(),
                vk::ImageLayout::eTransferDstOptimal,
                clear_color,
                range
            );

            auto const pre_readback = make_image_barrier(
                image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                },
                {
                    .layout = vk::ImageLayout::eTransferSrcOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferRead,
                }
            );

            record_image_barrier(cmd, pre_readback);

            vk::BufferImageCopy2 const readback_copy_region {
                .bufferOffset = 0U,
                .bufferRowLength = 0U,
                .bufferImageHeight = 0U,
                .imageSubresource = {
                    .aspectMask = vk::ImageAspectFlagBits::eColor,
                    .mipLevel = 0U,
                    .baseArrayLayer = 0U,
                    .layerCount = 1U,
                },
                .imageOffset = { .x = 0, .y = 0, .z = 0 },
                .imageExtent = { .width = 2U, .height = 2U, .depth = 1U },
            };

            vk::CopyImageToBufferInfo2 const readback_copy_info {
                .srcImage = image.handle(),
                .srcImageLayout = vk::ImageLayout::eTransferSrcOptimal,
                .dstBuffer = readback.handle(),
                .regionCount = 1U,
                .pRegions = &readback_copy_region,
            };

            cmd.copyImageToBuffer2(readback_copy_info);

            vk::BufferMemoryBarrier2 const pre_host_copy {
                .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
                .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

                .dstStageMask = vk::PipelineStageFlagBits2::eHost,
                .dstAccessMask = vk::AccessFlagBits2::eHostRead,

                .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
                .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

                .buffer = readback.handle(),
                .offset = 0U,
                .size = readback.size(),
            };

            vk::DependencyInfo const host_copy_info {
                .bufferMemoryBarrierCount = 1U,
                .pBufferMemoryBarriers = &pre_host_copy,
            };

            cmd.pipelineBarrier2(host_copy_info);
        }
    );

    std::array<std::uint8_t, 16> actual { };
    readback.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_EQ(actual, expected);
}

namespace
{

using Rgba8 = std::array<std::uint8_t, 4>;
Rgba8 constexpr black {   0U,   0U,   0U, 255U };
Rgba8 constexpr red   { 255U,   0U,   0U, 255U };
Rgba8 constexpr green {   0U, 255U,   0U, 255U };
Rgba8 constexpr blue  {   0U,   0U, 255U, 255U };
Rgba8 constexpr white { 255U, 255U, 255U, 255U };
Rgba8 constexpr padding {  17U,  34U,  51U,  68U };

static_assert(sizeof(Rgba8) == 4);
static_assert(std::is_trivially_copyable_v<Rgba8>);

}

TEST_F(ValidatedVulkanMemory, UploadsViaImage)
{
    std::array<Rgba8, 4> constexpr expected {
        red,  green,
        blue, white,
    };

    auto const bytes = std::as_bytes(std::span { expected });

    Buffer const upload {
        *_allocator,
        {
            .size = bytes.size(),
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    Image const image {
        *_allocator,
        {
            .extent = { 2U, 2U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eTransferSrc
                   | vk::ImageUsageFlagBits::eTransferDst,
        },
    };

    Buffer const readback {
        *_allocator,
        {
            .size = bytes.size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    upload.write_from(bytes);

    auto const range = full_subresource_range(image.description(),
                                            vk::ImageAspectFlagBits::eColor);

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            // 1. Transition the image for upload
            auto const pre_upload = make_image_barrier(
                image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .access = { },
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                }
            );

            record_image_barrier(cmd, pre_upload);

            // 2. Describe the copy region
            vk::BufferImageCopy2 const copy_region {
                .bufferOffset = 0U,
                .bufferRowLength = 0U,
                .bufferImageHeight = 0U,
                .imageSubresource = {
                    .aspectMask = vk::ImageAspectFlagBits::eColor,
                    .mipLevel = 0U,
                    .baseArrayLayer = 0U,
                    .layerCount = 1U,
                },
                .imageOffset = { .x = 0, .y = 0, .z = 0 },
                .imageExtent = { .width = 2U, .height = 2U, .depth = 1U },
            };

            vk::CopyBufferToImageInfo2 const upload_copy_info {
                .srcBuffer = upload.handle(),
                .dstImage = image.handle(),
                .dstImageLayout = vk::ImageLayout::eTransferDstOptimal,
                .regionCount = 1U,
                .pRegions = &copy_region,
            };

            // 3. Copy the upload buffer into the image
            cmd.copyBufferToImage2(upload_copy_info);

            // 4. Transition the image for readback.
            auto const pre_readback = make_image_barrier(
                image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                },
                {
                    .layout = vk::ImageLayout::eTransferSrcOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferRead,
                }
            );

            record_image_barrier(cmd, pre_readback);

            // 5. Copy the image into the readback buffer
            vk::CopyImageToBufferInfo2 const readback_copy_info {
                .srcImage = image.handle(),
                .srcImageLayout = vk::ImageLayout::eTransferSrcOptimal,
                .dstBuffer = readback.handle(),
                .regionCount = 1U,
                .pRegions = &copy_region,
            };

            cmd.copyImageToBuffer2(readback_copy_info);

            // 6. Establish GPU-to-host memory visibility
            vk::BufferMemoryBarrier2 const pre_host_copy {
                .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
                .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

                .dstStageMask = vk::PipelineStageFlagBits2::eHost,
                .dstAccessMask = vk::AccessFlagBits2::eHostRead,

                .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
                .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

                .buffer = readback.handle(),
                .offset = 0U,
                .size = readback.size(),
            };

            vk::DependencyInfo const host_copy_info {
                .bufferMemoryBarrierCount = 1U,
                .pBufferMemoryBarriers = &pre_host_copy,
            };

            cmd.pipelineBarrier2(host_copy_info);
        });

    std::array<Rgba8, 4U> actual { };
    readback.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_EQ(actual, expected);
}

TEST_F(ValidatedVulkanMemory, CopiesIntoImageSubregion)
{
    std::array<Rgba8, 4U> constexpr texels {
        red,  green,
        blue, white,
    };

    std::array<Rgba8, 16U> constexpr expected {
        black, black, black, black,
        black, red,   green, black,
        black, blue,  white, black,
        black, black, black, black,
    };

    Buffer const upload {
        *_allocator,
        {
            .size = std::as_bytes(std::span { texels }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    upload.write_from(std::as_bytes(std::span { texels }));

    Image const image {
        *_allocator,
        {
            .extent = { 4U, 4U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eTransferSrc
                   | vk::ImageUsageFlagBits::eTransferDst,
        },
    };

    Buffer const readback {
        *_allocator,
        {
            .size = std::as_bytes(std::span { expected }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    auto const full_range = full_subresource_range(image.description(),
                                                vk::ImageAspectFlagBits::eColor);

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            // 1. Clear the image
            auto const pre_clear = make_image_barrier(
                image.handle(),
                full_range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .access = { },
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                }
            );

            record_image_barrier(cmd, pre_clear);

            vk::ClearColorValue constexpr clear_color {
                std::array<float, 4U> { { 0.0f, 0.0f, 0.0f, 1.0f } }
            };

            cmd.clearColorImage(
                image.handle(),
                vk::ImageLayout::eTransferDstOptimal,
                clear_color,
                full_range
            );

            // 2. Synchronize the clear and subsequent upload
            auto const pre_upload = make_image_barrier(
                image.handle(),
                full_range,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                }
            );

            record_image_barrier(cmd, pre_upload);

            // 3. Describe the upload region
            vk::BufferImageCopy2 const upload_region {
                .bufferOffset = 0U,
                .bufferRowLength = 0U,
                .bufferImageHeight = 0U,
                .imageSubresource = {
                    .aspectMask = vk::ImageAspectFlagBits::eColor,
                    .mipLevel = 0U,
                    .baseArrayLayer = 0U,
                    .layerCount = 1U,
                },
                .imageOffset = { .x = 1, .y = 1, .z = 0 },
                .imageExtent = { .width = 2U, .height = 2U, .depth = 1U },
            };

            vk::CopyBufferToImageInfo2 const upload_copy_info {
                .srcBuffer = upload.handle(),
                .dstImage = image.handle(),
                .dstImageLayout = vk::ImageLayout::eTransferDstOptimal,
                .regionCount = 1U,
                .pRegions = &upload_region,
            };

            // 4. Copy the upload buffer into the image
            cmd.copyBufferToImage2(upload_copy_info);

            // 5. Transition the image for readback.
            auto const pre_readback = make_image_barrier(
                image.handle(),
                full_range,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear
                              | vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                },
                {
                    .layout = vk::ImageLayout::eTransferSrcOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferRead,
                }
            );

            record_image_barrier(cmd, pre_readback);

            // 6. Copy the image into the readback buffer
            vk::BufferImageCopy2 const readback_region {
                .bufferOffset = 0U,
                .bufferRowLength = 0U,
                .bufferImageHeight = 0U,
                .imageSubresource = {
                    .aspectMask = vk::ImageAspectFlagBits::eColor,
                    .mipLevel = 0U,
                    .baseArrayLayer = 0U,
                    .layerCount = 1U,
                },
                .imageOffset = { .x = 0, .y = 0, .z = 0 },
                .imageExtent = { .width = 4U, .height = 4U, .depth = 1U },
            };

            vk::CopyImageToBufferInfo2 const readback_copy_info {
                .srcImage = image.handle(),
                .srcImageLayout = vk::ImageLayout::eTransferSrcOptimal,
                .dstBuffer = readback.handle(),
                .regionCount = 1U,
                .pRegions = &readback_region,
            };

            cmd.copyImageToBuffer2(readback_copy_info);

            // 7. Establish GPU-to-host memory visibility
            vk::BufferMemoryBarrier2 const pre_host_copy {
                .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
                .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

                .dstStageMask = vk::PipelineStageFlagBits2::eHost,
                .dstAccessMask = vk::AccessFlagBits2::eHostRead,

                .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
                .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

                .buffer = readback.handle(),
                .offset = 0U,
                .size = readback.size(),
            };

            vk::DependencyInfo const host_copy_info {
                .bufferMemoryBarrierCount = 1U,
                .pBufferMemoryBarriers = &pre_host_copy,
            };

            cmd.pipelineBarrier2(host_copy_info);
        });

    std::array<Rgba8, 16U> actual { };
    readback.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_EQ(actual, expected);
}

TEST_F(ValidatedVulkanMemory, UploadsImageWithPaddedRows)
{
    std::array<Rgba8, 6U> constexpr texels {
        red,  green, padding,
        blue, white, padding,
    };

    std::array<Rgba8, 4U> constexpr expected {
        red,  green,
        blue, white,
    };

    Buffer const upload {
        *_allocator,
        {
            .size = std::as_bytes(std::span { texels }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    upload.write_from(std::as_bytes(std::span { texels }));

    Image const image {
        *_allocator,
        {
            .extent = { 4U, 4U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eTransferSrc
                   | vk::ImageUsageFlagBits::eTransferDst,
        },
    };

    Buffer const readback {
        *_allocator,
        {
            .size = std::as_bytes(std::span { expected }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    auto const full_range = full_subresource_range(image.description(),
                                                vk::ImageAspectFlagBits::eColor);

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            // 1. Clear the image
            auto const pre_clear = make_image_barrier(
                image.handle(),
                full_range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .access = { },
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                }
            );

            record_image_barrier(cmd, pre_clear);

            vk::ClearColorValue constexpr clear_color {
                std::array<float, 4U> { { 0.0f, 0.0f, 0.0f, 1.0f } }
            };

            cmd.clearColorImage(
                image.handle(),
                vk::ImageLayout::eTransferDstOptimal,
                clear_color,
                full_range
            );

            // 2. Synchronize the clear and subsequent upload
            auto const pre_upload = make_image_barrier(
                image.handle(),
                full_range,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                }
            );

            record_image_barrier(cmd, pre_upload);

            // 3. Describe the upload region
            vk::BufferImageCopy2 const upload_region {
                .bufferOffset = 0U,
                .bufferRowLength = 3U,
                .bufferImageHeight = 0U,
                .imageSubresource = {
                    .aspectMask = vk::ImageAspectFlagBits::eColor,
                    .mipLevel = 0U,
                    .baseArrayLayer = 0U,
                    .layerCount = 1U,
                },
                .imageOffset = { .x = 1, .y = 1, .z = 0 },
                .imageExtent = { .width = 2U, .height = 2U, .depth = 1U },
            };

            vk::CopyBufferToImageInfo2 const upload_copy_info {
                .srcBuffer = upload.handle(),
                .dstImage = image.handle(),
                .dstImageLayout = vk::ImageLayout::eTransferDstOptimal,
                .regionCount = 1U,
                .pRegions = &upload_region,
            };

            // 4. Copy the upload buffer into the image
            cmd.copyBufferToImage2(upload_copy_info);

            // 5. Transition the image for readback.
            auto const pre_readback = make_image_barrier(
                image.handle(),
                full_range,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear
                              | vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                },
                {
                    .layout = vk::ImageLayout::eTransferSrcOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferRead,
                }
            );

            record_image_barrier(cmd, pre_readback);

            // 6. Copy the image into the readback buffer
            auto readback_region = upload_region;
            readback_region.bufferRowLength = 0U;

            vk::CopyImageToBufferInfo2 const readback_copy_info {
                .srcImage = image.handle(),
                .srcImageLayout = vk::ImageLayout::eTransferSrcOptimal,
                .dstBuffer = readback.handle(),
                .regionCount = 1U,
                .pRegions = &readback_region,
            };

            cmd.copyImageToBuffer2(readback_copy_info);

            // 7. Establish GPU-to-host memory visibility
            vk::BufferMemoryBarrier2 const pre_host_copy {
                .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
                .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

                .dstStageMask = vk::PipelineStageFlagBits2::eHost,
                .dstAccessMask = vk::AccessFlagBits2::eHostRead,

                .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
                .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

                .buffer = readback.handle(),
                .offset = 0U,
                .size = readback.size(),
            };

            vk::DependencyInfo const host_copy_info {
                .bufferMemoryBarrierCount = 1U,
                .pBufferMemoryBarriers = &pre_host_copy,
            };

            cmd.pipelineBarrier2(host_copy_info);
        });

    std::array<Rgba8, 4U> actual { };
    readback.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_EQ(actual, expected);
}

TEST_F(ValidatedVulkanMemory, AccessesMipLevelsIndependently)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 4U, .height = 4U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eTransferSrc
                     | vk::ImageUsageFlagBits::eTransferDst,
            .mip_levels = 2U,
        },
    };

    vk::ImageSubresourceRange const range_mip0 {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    auto range_mip1 = range_mip0;
    range_mip1.baseMipLevel = 1U;

    std::array<Rgba8, 20U> expected { };
    std::fill_n(expected.begin(), 16U, red);
    std::fill_n(expected.begin() + 16, 4U, green);

    Buffer const readback {
        *_allocator,
        {
            .size = std::as_bytes(std::span { expected }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            // Transition mip0 for clearing, clear, and transition for readback
            auto const pre_mip0_clear = make_image_barrier(
                image.handle(),
                range_mip0,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .access = { },
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                }
            );

            record_image_barrier(cmd, pre_mip0_clear);

            vk::ClearColorValue clear_color {
                std::array<float, 4U> { { 1.0f, 0.0f, 0.0f, 1.0f } }
            };

            cmd.clearColorImage(
                image.handle(),
                vk::ImageLayout::eTransferDstOptimal,
                clear_color,
                range_mip0
            );

            auto const pre_mip0_readback = make_image_barrier(
                image.handle(),
                range_mip0,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                },
                {
                    .layout = vk::ImageLayout::eTransferSrcOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferRead,
                }
            );

            record_image_barrier(cmd, pre_mip0_readback);

            // Transition mip1 for clearing, clear, and transition for readback
            auto const pre_mip1_clear = make_image_barrier(
                image.handle(),
                range_mip1,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .access = { },
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                }
            );

            record_image_barrier(cmd, pre_mip1_clear);

            clear_color = std::array<float, 4U> { { 0.0f, 1.0f, 0.0f, 1.0f } };

            cmd.clearColorImage(
                image.handle(),
                vk::ImageLayout::eTransferDstOptimal,
                clear_color,
                range_mip1
            );

            auto const pre_mip1_readback = make_image_barrier(
                image.handle(),
                range_mip1,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                },
                {
                    .layout = vk::ImageLayout::eTransferSrcOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferRead,
                }
            );

            record_image_barrier(cmd, pre_mip1_readback);

            // Copy back to host
            vk::BufferImageCopy2 const region_mip0 {
                .bufferOffset = 0U,
                .imageSubresource = {
                    .aspectMask = vk::ImageAspectFlagBits::eColor,
                    .mipLevel = 0U,
                    .baseArrayLayer = 0U,
                    .layerCount = 1U,
                },
                .imageOffset = { .x = 0, .y = 0, .z = 0 },
                .imageExtent = { .width = 4U, .height = 4U, .depth = 1U },
            };

            auto region_mip1 = region_mip0;
            region_mip1.bufferOffset = 16U * sizeof(Rgba8);
            region_mip1.imageSubresource.mipLevel = 1U;
            region_mip1.imageExtent = vk::Extent3D { .width = 2U, .height = 2U, .depth = 1U };

            std::array copy_regions { region_mip0, region_mip1 };

            vk::CopyImageToBufferInfo2 const readback_copy_info {
                .srcImage = image.handle(),
                .srcImageLayout = vk::ImageLayout::eTransferSrcOptimal,
                .dstBuffer = readback.handle(),
                .regionCount = static_cast<std::uint32_t>(copy_regions.size()),
                .pRegions = copy_regions.data(),
            };

            cmd.copyImageToBuffer2(readback_copy_info);

            vk::BufferMemoryBarrier2 const pre_host_copy {
                .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
                .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

                .dstStageMask = vk::PipelineStageFlagBits2::eHost,
                .dstAccessMask = vk::AccessFlagBits2::eHostRead,

                .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
                .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

                .buffer = readback.handle(),
                .offset = 0U,
                .size = readback.size(),
            };

            vk::DependencyInfo const host_copy_info {
                .bufferMemoryBarrierCount = 1U,
                .pBufferMemoryBarriers = &pre_host_copy,
            };

            cmd.pipelineBarrier2(host_copy_info);
        });

    std::array<Rgba8, 20> actual { };
    readback.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_EQ(actual, expected);
}

} // namespace cb::vulkan