#include "CylinderBank/vulkan/commands/submit_and_wait.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"
#include "CylinderBank/vulkan/presentation/PresentationFrame.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <span>
#include <utility>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST_F(ValidatedVulkanDevice, CreatesIndependentPresentationFrames)
{
    PresentationFrame const frame_a { *_logical_device };
    PresentationFrame const frame_b { *_logical_device };

    ASSERT_EQ(frame_a.buffers.size(), 1U);
    ASSERT_EQ(frame_b.buffers.size(), 1U);

    EXPECT_NE(*frame_a.pool.native(), *frame_b.pool.native());
    EXPECT_NE(*frame_a.buffers.front(), *frame_b.buffers.front());
    EXPECT_NE(*frame_a.image_available, *frame_b.image_available);
    EXPECT_NE(*frame_a.submission_complete, *frame_b.submission_complete);
}

// A newly created frame must be usable without first submitting GPU work
TEST_F(ValidatedVulkanDevice, CreatesInitiallySignaledSubmissionFence)
{
    PresentationFrame const frame { *_logical_device };

    EXPECT_EQ(frame.submission_complete.getStatus(), vk::Result::eSuccess);
}

// The command pool must be compatible with the queue to which its buffers will be submitted
TEST_F(ValidatedVulkanDevice, UsesGraphicsQueueFamily)
{
    PresentationFrame const frame { *_logical_device };
    EXPECT_EQ(frame.pool.queue_family_index(), _logical_device->graphics_queue_family_index());
}

// Recycling one frame's recording resources must not invalidate another frame's command buffers
TEST_F(ValidatedVulkanDevice, ResetsFramePoolIndependently)
{
    PresentationFrame const frame_a { *_logical_device };
    PresentationFrame const frame_b { *_logical_device };

    ASSERT_EQ(frame_a.buffers.size(), 1U);
    ASSERT_EQ(frame_b.buffers.size(), 1U);
    ASSERT_NE(*frame_a.pool.native(), *frame_b.pool.native());

    frame_a.buffers.front().begin(vk::CommandBufferBeginInfo {
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
    });
    frame_a.buffers.front().end();

    frame_b.buffers.front().begin(vk::CommandBufferBeginInfo {
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
    });
    frame_b.buffers.front().end();

    frame_a.pool.reset();

    auto result = submit_and_wait(*_logical_device, frame_b.buffers.front());
    EXPECT_EQ(result, vk::Result::eSuccess);

    frame_a.buffers.front().begin(vk::CommandBufferBeginInfo {
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
    });
    frame_a.buffers.front().end();

    result = submit_and_wait(*_logical_device, frame_a.buffers.front());
    EXPECT_EQ(result, vk::Result::eSuccess);
}

TEST_F(ValidatedVulkanMemory, RetiresStagingBufferAfterSubmission)
{
    std::array<std::uint32_t, 4> constexpr expected {
        0x12345678U,
        0xABCDEF01U,
        0xDEADBEEFU,
        0x87654321U,
    };

    auto const bytes = std::as_bytes(std::span { expected });

    auto const upload_size   = bytes.size();
    auto const readback_size = bytes.size();

    Buffer upload {
        *_allocator,
        {
            .size = upload_size,
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    Buffer const readback {
        *_allocator,
        {
            .size = readback_size,
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    upload.write_from(bytes);

    PresentationFrame frame { *_logical_device };

    auto const &cmd_buffer = frame.buffers.front();

    cmd_buffer.begin(vk::CommandBufferBeginInfo {
        .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
    });

    vk::BufferCopy2 const region {
        .srcOffset = 0U,
        .dstOffset = 0U,
        .size = readback_size,
    };

    vk::CopyBufferInfo2 const copy_info {
        .srcBuffer = upload.handle(),
        .dstBuffer = readback.handle(),
        .regionCount = 1U,
        .pRegions = &region,
    };

    cmd_buffer.copyBuffer2(copy_info);

    vk::BufferMemoryBarrier2 const pre_readback {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eHost,
        .dstAccessMask = vk::AccessFlagBits2::eHostRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = readback.handle(),
        .offset = 0U,
        .size = readback_size,
    };

    vk::DependencyInfo const dependency_info {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &pre_readback,
    };

    cmd_buffer.pipelineBarrier2(dependency_info);
    cmd_buffer.end();

    frame.retired_resources.retain(std::move(upload));

    EXPECT_FALSE(upload.handle());
    EXPECT_EQ(frame.retired_resources.size(), 1U);

    vk::CommandBufferSubmitInfo const cmd_submit_info {
        .commandBuffer = cmd_buffer,
        .deviceMask = 1U,
    };

    vk::SubmitInfo2 const submit_info {
        .commandBufferInfoCount = 1U,
        .pCommandBufferInfos = &cmd_submit_info,
    };

    try
    {
        _logical_device->native().resetFences(*frame.submission_complete);
        _logical_device->graphics_queue().submit2(submit_info, *frame.submission_complete);

        recycle_frame(*_logical_device, frame);
    }
    catch(...)
    {
        _logical_device->graphics_queue().waitIdle();
        throw;
    }

    EXPECT_EQ(frame.retired_resources.size(), 0U);

    std::array<std::uint32_t, 4> actual { };
    readback.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_EQ(actual, expected);
}

} // namespace cb::vulkan