#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"

#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>
#include <array>
#include <cstdint>
#include <span>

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

    record_and_wait([&](vk::CommandBuffer const cmd)
        {
            auto const pre_clear = make_image_barrier(
                image.native(),
                range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .accesses = { },
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .accesses = vk::AccessFlagBits2::eTransferWrite,
                });

            record_image_barrier(cmd, pre_clear);

            vk::ClearColorValue constexpr clear_color {
                std::array<float, 4U> { { 1.0f, 0.0f, 1.0f, 1.0f } }
            };

            cmd.clearColorImage(
                image.native(),
                vk::ImageLayout::eTransferDstOptimal,
                clear_color,
                range
            );

            auto const pre_readback = make_image_barrier(
                image.native(),
                range,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .accesses = vk::AccessFlagBits2::eTransferWrite,
                },
                {
                    .layout = vk::ImageLayout::eTransferSrcOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .accesses = vk::AccessFlagBits2::eTransferRead,
                });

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
                .srcImage = image.native(),
                .srcImageLayout = vk::ImageLayout::eTransferSrcOptimal,
                .dstBuffer = readback.native(),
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

                .buffer = readback.native(),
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

} // namespace cb::vulkan