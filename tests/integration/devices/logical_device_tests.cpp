#include <gtest/gtest.h>

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "fixtures/ValidatedVulkanInstance.hpp"

namespace cb::vulkan
{

TEST_F(ValidatedVulkanInstance, CreatesLogicalDevice)
{
    PhysicalDevice const physical_device { *_instance };
    LogicalDevice const logical_device { physical_device };

    EXPECT_TRUE(static_cast<bool>(*logical_device.native()));
}

TEST_F(ValidatedVulkanInstance, RetrievesGraphicsQueue)
{
    PhysicalDevice const physical_device { *_instance };
    LogicalDevice const logical_device { physical_device };

    EXPECT_TRUE(static_cast<bool>(*logical_device.graphics_queue()));
}

TEST_F(ValidatedVulkanInstance, PreservesGraphicsQueueFamilyIndex)
{
    PhysicalDevice const physical_device { *_instance };
    LogicalDevice const logical_device { physical_device };

    EXPECT_EQ(logical_device.graphics_queue_family_index(),
              physical_device.plan().graphics_queue_family_index);
}

TEST_F(ValidatedVulkanInstance, RetrievesExpectedGraphicsQueue)
{
    PhysicalDevice const physical_device { *_instance };
    LogicalDevice const logical_device { physical_device };

    auto const expected_queue =
        logical_device.native().getQueue(
            physical_device.plan().graphics_queue_family_index,
            0U
        );

    EXPECT_EQ(*logical_device.graphics_queue(), *expected_queue);
}

TEST_F(ValidatedVulkanInstance, LogicalApiVersionMatchesPhysicalApiVersion)
{
    PhysicalDevice const physical_device { *_instance };
    LogicalDevice const logical_device { physical_device };

    EXPECT_EQ(logical_device.api_version(), physical_device.plan().api_version);
}

} // namespace cb::vulkan