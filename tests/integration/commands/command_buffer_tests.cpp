#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "CylinderBank/vulkan/commands/submit_and_wait.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"
#include "one_timesubmit_and_wait.hpp"

#include <cstddef>
#include <gtest/gtest.h>
#include <set>
#include <stdexcept>
#include <vector>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST_F(ValidatedVulkanDevice, AllocatesPrimaryCommandBuffer)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    auto const buffers = pool.allocate_primary_buffers();

    ASSERT_EQ(buffers.size(), 1U);
    EXPECT_TRUE(static_cast<bool>(*buffers.front()));
}

TEST_F(ValidatedVulkanDevice, AllocatesMultipleCommandBuffers)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    auto const buffers = pool.allocate_primary_buffers(3U);

    ASSERT_EQ(buffers.size(), 3U);

    for (auto const &buffer : buffers)
    {
        EXPECT_TRUE(static_cast<bool>(*buffer));
    }

    EXPECT_NE(*buffers[0], *buffers[1]);
    EXPECT_NE(*buffers[1], *buffers[2]);
    EXPECT_NE(*buffers[0], *buffers[2]);
}

TEST_F(ValidatedVulkanDevice, AllocatesMultipleCommandBuffersTwice)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    auto const buffers_a = pool.allocate_primary_buffers(3U);
    ASSERT_EQ(buffers_a.size(), 3U);

    auto const buffers_b = pool.allocate_primary_buffers(3U);
    ASSERT_EQ(buffers_b.size(), 3U);

    std::set<vk::CommandBuffer> unique_handles;

    for (auto const &buffer : buffers_a)
    {
        EXPECT_TRUE(static_cast<bool>(*buffer));
        unique_handles.insert(*buffer);
    }

    for (auto const &buffer : buffers_b)
    {
        EXPECT_TRUE(static_cast<bool>(*buffer));
        unique_handles.insert(*buffer);
    }

    // If there are six map entries, all of the buffers are genuinely unique
    EXPECT_EQ(unique_handles.size(), 6U);
}

TEST_F(ValidatedVulkanDevice, RejectsZeroCommandBufferAllocation)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    EXPECT_THROW(
        static_cast<void>(pool.allocate_primary_buffers(0U)),
        std::invalid_argument
    );
}

TEST_F(ValidatedVulkanDevice, RecordPrimaryCommandBuffer)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    auto const buffers = pool.allocate_primary_buffers();
    ASSERT_EQ(buffers.size(), 1U);

    auto const &cmd_buffer = buffers.front();

    cmd_buffer.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );

    cmd_buffer.end();
}

TEST_F(ValidatedVulkanDevice, SubmitsRecordedCommandBuffer)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    auto const buffers = pool.allocate_primary_buffers();
    ASSERT_EQ(buffers.size(), 1U);

    auto const &cmd_buffer = buffers.front();

    cmd_buffer.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );

    cmd_buffer.end();

    auto const result = submit_and_wait(*_logical_device, cmd_buffer);
    EXPECT_EQ(result, vk::Result::eSuccess);
}

TEST_F(ValidatedVulkanDevice, SubmitsMultipleCommandBuffers)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    auto const buffers = pool.allocate_primary_buffers(3U);
    ASSERT_EQ(buffers.size(), 3U);

    auto const result = one_time_submit_and_wait(*_logical_device, buffers);
    EXPECT_EQ(result, vk::Result::eSuccess);
}

TEST_F(ValidatedVulkanDevice, ReusesBufferAfterPoolReset)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    auto const buffers = pool.allocate_primary_buffers();
    ASSERT_EQ(buffers.size(), 1U);

    auto const &cmd_buffer = buffers.front();
    auto const original_handle = *cmd_buffer;

    for (std::size_t i = 0U; i < 3U; ++i)
    {
        cmd_buffer.begin(
            vk::CommandBufferBeginInfo {
                .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
            }
        );
        cmd_buffer.end();

        auto const result = submit_and_wait(*_logical_device, cmd_buffer);
        ASSERT_EQ(result, vk::Result::eSuccess);

        pool.reset();

        EXPECT_EQ(*cmd_buffer, original_handle);
    }
}

TEST_F(ValidatedVulkanDevice, ResetsAndReusesAllAllocatedCommandBuffers)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    auto const buffers = pool.allocate_primary_buffers(3U);
    ASSERT_EQ(buffers.size(), 3U);

    std::vector<vk::CommandBuffer> original_handles;

    for (auto const &buffer : buffers)
    {
        original_handles.push_back(*buffer);
    }

    auto result = one_time_submit_and_wait(*_logical_device, buffers);
    ASSERT_EQ(result, vk::Result::eSuccess);

    pool.reset();

    for (std::size_t i = 0U; i < buffers.size(); ++i)
    {
        EXPECT_EQ(*buffers[i], original_handles[i]);
    }

    result = one_time_submit_and_wait(*_logical_device, buffers);
    EXPECT_EQ(result, vk::Result::eSuccess);
}

TEST_F(ValidatedVulkanDevice, ResetDoesNotAffectOtherPools)
{
    CommandPool pool_a {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    CommandPool pool_b {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    ASSERT_NE(*pool_a.native(), *pool_b.native());

    auto const buffers_a = pool_a.allocate_primary_buffers();
    ASSERT_EQ(buffers_a.size(), 1U);
    auto const &buffer_a = buffers_a.front();

    auto const buffers_b = pool_b.allocate_primary_buffers();
    ASSERT_EQ(buffers_b.size(), 1U);
    auto const &buffer_b = buffers_b.front();

    buffer_a.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );
    buffer_a.end();

    buffer_b.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );
    buffer_b.end();

    auto result = submit_and_wait(*_logical_device, buffer_a);
    ASSERT_EQ(result, vk::Result::eSuccess);

    pool_a.reset();

    result = submit_and_wait(*_logical_device, buffer_b);
    EXPECT_EQ(result, vk::Result::eSuccess);
}

} // namespace cb::vulkan