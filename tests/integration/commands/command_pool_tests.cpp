#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

#include <gtest/gtest.h>
#include <cstdint>
#include <type_traits>
#include <utility>

namespace cb::vulkan
{

static_assert(!std::is_default_constructible_v<CommandPool>);
static_assert(!std::is_copy_constructible_v<CommandPool>);
static_assert(!std::is_constructible_v<CommandPool, CommandPool &>);
static_assert(!std::is_constructible_v<CommandPool, CommandPool const &&>);
static_assert(!std::is_copy_assignable_v<CommandPool>);
static_assert(!std::is_assignable_v<CommandPool &, CommandPool &>);
static_assert(!std::is_assignable_v<CommandPool &, CommandPool const &&>);
static_assert(!std::is_move_constructible_v<CommandPool>);
static_assert(!std::is_move_assignable_v<CommandPool>);
static_assert(std::is_nothrow_destructible_v<CommandPool>);

static_assert(std::is_constructible_v<CommandPool, LogicalDevice &, std::uint32_t>);
static_assert(std::is_constructible_v<CommandPool, LogicalDevice const &, std::uint32_t>);

// Reject temporary parent objects.
static_assert(!std::is_constructible_v<CommandPool, LogicalDevice &&, std::uint32_t>);
static_assert(!std::is_constructible_v<CommandPool, LogicalDevice const &&, std::uint32_t>);

template<typename T>
concept CanAllocatePrimary = requires(T &&pool)
{
    std::forward<T>(pool).allocate_primary_buffers();
};

static_assert( CanAllocatePrimary<CommandPool &>);
static_assert(!CanAllocatePrimary<CommandPool const &>);
static_assert(!CanAllocatePrimary<CommandPool &&>);
static_assert(!CanAllocatePrimary<CommandPool const &&>);

TEST_F(ValidatedVulkanDevice, CreatesCommandPool)
{
    CommandPool const pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    EXPECT_TRUE(static_cast<bool>(*pool.native()));
}

TEST_F(ValidatedVulkanDevice, CommandPoolUsesGraphicsQueueFamilyIndex)
{
    CommandPool const pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index()
    };

    EXPECT_EQ(pool.queue_family_index(),
              _logical_device->graphics_queue_family_index());
}

} // namespace cb::vulkan