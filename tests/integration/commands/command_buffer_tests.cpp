#include <gtest/gtest.h>

#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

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

} // namespace cb::vulkan