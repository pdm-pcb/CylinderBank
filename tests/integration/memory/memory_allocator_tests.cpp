#include "CylinderBank/vulkan/memory/MemoryAllocator.hpp"
#include "CylinderBank/vulkan/Instance.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

#include <gtest/gtest.h>
#include <type_traits>
#include <vk_mem_alloc.h>

namespace cb::vulkan
{

static_assert(!std::is_default_constructible_v<MemoryAllocator>);
static_assert(!std::is_copy_constructible_v<MemoryAllocator>);
static_assert(!std::is_constructible_v<MemoryAllocator, MemoryAllocator &>);
static_assert(!std::is_constructible_v<MemoryAllocator, MemoryAllocator const &&>);
static_assert(!std::is_copy_assignable_v<MemoryAllocator>);
static_assert(!std::is_assignable_v<MemoryAllocator &, MemoryAllocator &>);
static_assert(!std::is_assignable_v<MemoryAllocator &, MemoryAllocator const &&>);
static_assert(!std::is_move_constructible_v<MemoryAllocator>);
static_assert(!std::is_move_assignable_v<MemoryAllocator>);
static_assert(std::is_nothrow_destructible_v<MemoryAllocator>);

static_assert(std::is_constructible_v<MemoryAllocator, LogicalDevice &>);
static_assert(std::is_constructible_v<MemoryAllocator, LogicalDevice const &>);

// Reject temporary parent objects.
static_assert(!std::is_constructible_v<MemoryAllocator, LogicalDevice &&>);
static_assert(!std::is_constructible_v<MemoryAllocator, LogicalDevice const &&>);

TEST_F(ValidatedVulkanDevice, CreatesAllocator)
{
    MemoryAllocator const allocator { *_logical_device };
    EXPECT_NE(allocator.handle(), nullptr);
}

TEST_F(ValidatedVulkanDevice, AllocatorUsesExpectedVulkanHandles)
{
    MemoryAllocator const allocator { *_logical_device };
    ASSERT_NE(allocator.handle(), nullptr);

    ::VmaAllocatorInfo info { };
    ::vmaGetAllocatorInfo(allocator.handle(), &info);

    EXPECT_EQ(info.instance,       *_instance->native());
    EXPECT_EQ(info.physicalDevice, *_physical_device->native());
    EXPECT_EQ(info.device,         *_logical_device->native());
}

} // namespace cb::vulkan