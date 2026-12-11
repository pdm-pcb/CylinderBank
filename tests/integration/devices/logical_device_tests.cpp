#include <gtest/gtest.h>

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

namespace cb::vulkan
{

namespace
{

static_assert(std::is_constructible_v<LogicalDevice,  PhysicalDevice &>);
static_assert(std::is_constructible_v<LogicalDevice,  PhysicalDevice const &>);
static_assert(!std::is_constructible_v<LogicalDevice, PhysicalDevice &&>);
static_assert(!std::is_constructible_v<LogicalDevice, PhysicalDevice const &&>);

static_assert(!std::is_copy_constructible_v<LogicalDevice>);
static_assert(!std::is_copy_assignable_v   <LogicalDevice>);
static_assert(!std::is_move_constructible_v<LogicalDevice>);
static_assert(!std::is_move_assignable_v   <LogicalDevice>);

}

TEST_F(ValidatedVulkanDevice, CreatesLogicalDevice)
{
    EXPECT_TRUE(static_cast<bool>(*_logical_device->native()));
}

TEST_F(ValidatedVulkanDevice, RetrievesGraphicsQueue)
{
    EXPECT_TRUE(static_cast<bool>(*_logical_device->graphics_queue()));
}

TEST_F(ValidatedVulkanDevice, PreservesGraphicsQueueFamilyIndex)
{
    EXPECT_EQ(_logical_device->graphics_queue_family_index(),
              _physical_device->plan().graphics_queue_family_index);
}

TEST_F(ValidatedVulkanDevice, RetrievesExpectedGraphicsQueue)
{
    auto const expected_queue =
        _logical_device->native().getQueue(
            _physical_device->plan().graphics_queue_family_index,
            0U
        );

    EXPECT_EQ(*_logical_device->graphics_queue(), *expected_queue);
}

TEST_F(ValidatedVulkanDevice, LogicalApiVersionMatchesPhysicalApiVersion)
{
    EXPECT_EQ(_logical_device->api_version(),
              _physical_device->plan().api_version);
}

} // namespace cb::vulkan
