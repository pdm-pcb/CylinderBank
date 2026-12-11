#include <gtest/gtest.h>

#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

#include <chrono>

namespace cb::vulkan
{
namespace
{

[[nodiscard]]
vk::Result submit_and_wait(LogicalDevice const &logical_device,
                           vk::raii::CommandBuffer const &cmd_buffer)
{
    vk::CommandBufferSubmitInfo cmd_submit_info {
        .commandBuffer = *cmd_buffer,
        .deviceMask = 1U,
    };

    vk::SubmitInfo2 const submit_info {
        .commandBufferInfoCount = 1U,
        .pCommandBufferInfos = &cmd_submit_info,
    };

    auto const &device = logical_device.native();
    auto const &queue = logical_device.graphics_queue();

    vk::raii::Fence const fence {
        device,
        vk::FenceCreateInfo { }
    };

    queue.submit2(submit_info, *fence);

    using namespace std::chrono_literals;
    auto constexpr timeout = std::chrono::nanoseconds(5s);

    auto const result = device.waitForFences(
        *fence,
        vk::True,
        timeout.count()
    );

    if (result == vk::Result::eTimeout)
    {
        queue.waitIdle();
    }

    return result;
}

[[nodiscard]]
vk::Result one_time_submit_and_wait(LogicalDevice const &logical_device,
                                    vk::raii::CommandBuffers const &cmd_buffers)
{
    std::vector<vk::CommandBufferSubmitInfo> cmd_submit_infos(cmd_buffers.size());

    auto const &device = logical_device.native();
    auto const &queue = logical_device.graphics_queue();

    for (std::size_t i = 0U; i < cmd_buffers.size(); ++i)
    {
        cmd_buffers[i].begin(
            vk::CommandBufferBeginInfo {
                .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
            }
        );

        cmd_buffers[i].end();

        cmd_submit_infos[i].commandBuffer = *cmd_buffers[i];
        cmd_submit_infos[i].deviceMask = 1U;
    }

    vk::SubmitInfo2 const submit_info {
        .commandBufferInfoCount = static_cast<std::uint32_t>(cmd_submit_infos.size()),
        .pCommandBufferInfos = cmd_submit_infos.data(),
    };

    vk::raii::Fence const fence {
        device,
        vk::FenceCreateInfo { }
    };

    queue.submit2(submit_info, *fence);

    using namespace std::chrono_literals;
    auto constexpr timeout = std::chrono::nanoseconds(5s);

    auto const result = device.waitForFences(
        *fence,
        vk::True,
        timeout.count()
    );

    if (result == vk::Result::eTimeout)
    {
        queue.waitIdle();
    }

    return result;
}

}

TEST_F(ValidatedVulkanDevice, AllocatesPrimaryCommandBuffer)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    auto const buffers = pool.allocate_primary();

    ASSERT_EQ(buffers.size(), 1U);
    EXPECT_TRUE(static_cast<bool>(*buffers.front()));
}

TEST_F(ValidatedVulkanDevice, AllocatesMultipleCommandBuffers)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    auto const buffers = pool.allocate_primary(3U);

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

    auto const buffers_a = pool.allocate_primary(3U);
    ASSERT_EQ(buffers_a.size(), 3U);

    auto const buffers_b = pool.allocate_primary(3U);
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
        static_cast<void>(pool.allocate_primary(0U)),
        std::invalid_argument
    );
}

TEST_F(ValidatedVulkanDevice, RecordPrimaryCommandBuffer)
{
    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    auto const buffers = pool.allocate_primary();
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

    auto const buffers = pool.allocate_primary();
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

    auto const buffers = pool.allocate_primary(3U);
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

    auto const buffers = pool.allocate_primary();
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

    auto const buffers = pool.allocate_primary(3U);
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

    auto const buffers_a = pool_a.allocate_primary();
    ASSERT_EQ(buffers_a.size(), 1U);
    auto const &buffer_a = buffers_a.front();

    auto const buffers_b = pool_b.allocate_primary();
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