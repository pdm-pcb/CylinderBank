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

} // namespace cb::vulkan