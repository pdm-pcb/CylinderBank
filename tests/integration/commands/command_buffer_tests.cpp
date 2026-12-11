#include <gtest/gtest.h>

#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

#include <chrono>

namespace cb::vulkan
{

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

    auto const &device = _logical_device->native();
    auto const &queue = _logical_device->graphics_queue();

    vk::CommandBufferSubmitInfo cmd_submit_info {
        .commandBuffer = *cmd_buffer,
        .deviceMask = 1U,
    };

    vk::SubmitInfo2 const submit_info {
        .commandBufferInfoCount = 1U,
        .pCommandBufferInfos = &cmd_submit_info,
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

    std::vector<vk::CommandBufferSubmitInfo> cmd_submit_infos(buffers.size());

    auto const &device = _logical_device->native();
    auto const &queue = _logical_device->graphics_queue();

    for (std::size_t i = 0U; i < buffers.size(); ++i)
    {
        buffers[i].begin(
            vk::CommandBufferBeginInfo {
                .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
            }
        );

        buffers[i].end();

        ASSERT_LT(i, cmd_submit_infos.size());

        cmd_submit_infos[i].commandBuffer = *buffers[i];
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

    EXPECT_EQ(result, vk::Result::eSuccess);
}

} // namespace cb::vulkan