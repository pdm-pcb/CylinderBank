#include "CylinderBank/vulkan/presentation/PresentationFrame.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

#include <gtest/gtest.h>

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

} // namespace cb::vulkan