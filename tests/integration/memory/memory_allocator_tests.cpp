#include <gtest/gtest.h>

#include "CylinderBank/vulkan/memory/MemoryAllocator.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

namespace cb::vulkan
{

static_assert(std::is_constructible_v<MemoryAllocator,  LogicalDevice &>);
static_assert(std::is_constructible_v<MemoryAllocator,  LogicalDevice const &>);
static_assert(!std::is_constructible_v<MemoryAllocator, LogicalDevice &&>);
static_assert(!std::is_constructible_v<MemoryAllocator, LogicalDevice const &&>);

static_assert(!std::is_copy_constructible_v<MemoryAllocator>);
static_assert(!std::is_copy_assignable_v   <MemoryAllocator>);
static_assert(!std::is_move_constructible_v<MemoryAllocator>);
static_assert(!std::is_move_assignable_v   <MemoryAllocator>);

TEST_F(ValidatedVulkanDevice, CreatesAllocator)
{
    MemoryAllocator const allocator { *_logical_device };
    EXPECT_NE(allocator.native(), nullptr);
}

TEST_F(ValidatedVulkanDevice, AllocatorUsesExpectedVulkanHandles)
{
    MemoryAllocator const allocator { *_logical_device };
    ASSERT_NE(allocator.native(), nullptr);

    ::VmaAllocatorInfo info { };
    ::vmaGetAllocatorInfo(allocator.native(), &info);

    EXPECT_EQ(info.instance,       *_instance->native());
    EXPECT_EQ(info.physicalDevice, *_physical_device->native());
    EXPECT_EQ(info.device,         *_logical_device->native());
}

} // namespace cb::vulkan