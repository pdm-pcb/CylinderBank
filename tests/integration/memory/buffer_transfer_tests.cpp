#include <gtest/gtest.h>

#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"
#include "submit_and_wait.hpp"

namespace cb::vulkan
{

TEST_F(ValidatedVulkanMemory, CopiesBufferContents)
{
    std::array<std::uint32_t, 4> constexpr expected {
        0x12345678U,
        0xABCDEF01U,
        0xDEADBEEFU,
        0xCAFEBABEU,
    };

    auto const bytes = std::as_bytes(std::span { expected });

    Buffer source {
        *_allocator,
        {
            .size = bytes.size(),
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    Buffer const destination {
        *_allocator,
        {
            .size = bytes.size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    source.write_from(bytes);

    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index(),
    };

    auto const cmd_buffers = pool.allocate_primary();
    ASSERT_EQ(cmd_buffers.size(), 1U);

    auto const &cmd_buffer = cmd_buffers.front();

    cmd_buffer.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );

    vk::BufferCopy2 const region {
        .srcOffset = 0U,
        .dstOffset = 0U,
        .size = bytes.size(),
    };

    vk::CopyBufferInfo2 const copy_info {
        .srcBuffer = source.native(),
        .dstBuffer = destination.native(),
        .regionCount = 1U,
        .pRegions = &region,
    };

    cmd_buffer.copyBuffer2(copy_info);

    vk::BufferMemoryBarrier2 const barrier {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eHost,
        .dstAccessMask = vk::AccessFlagBits2::eHostRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = destination.native(),
        .offset = 0U,
        .size = bytes.size(),
    };

    vk::DependencyInfo const dependency_info {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &barrier,
    };

    cmd_buffer.pipelineBarrier2(dependency_info);

    cmd_buffer.end();

    auto const result = submit_and_wait(*_logical_device, cmd_buffer);

    ASSERT_EQ(result, vk::Result::eSuccess);

    std::array<std::uint32_t, 4> actual { };

    destination.read_into(std::as_writable_bytes(std::span {actual}));

    EXPECT_EQ(actual, expected);
}

} // namespace cb::vulkan