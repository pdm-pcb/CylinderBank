#ifndef FIXTURES_VALIDATED_VULKAN_DEVICE_HPP
#define FIXTURES_VALIDATED_VULKAN_DEVICE_HPP

#include "fixtures/ValidatedVulkanInstance.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"

#include <memory>

namespace cb::vulkan
{

class ValidatedVulkanDevice : public ValidatedVulkanInstance
{
protected:
    std::unique_ptr<PhysicalDevice> _physical_device;
    std::unique_ptr<LogicalDevice>  _logical_device;

    void SetUp() override
    {
        ValidatedVulkanInstance::SetUp();

        _physical_device = std::make_unique<PhysicalDevice>(*_instance);
        _logical_device  = std::make_unique<LogicalDevice>(*_physical_device);
    }

    void TearDown() override
    {
        _logical_device.reset();
        _physical_device.reset();

        ValidatedVulkanInstance::TearDown();
    }
};

} // namespace cb::vulkan

#endif // FIXTURES_VALIDATED_VULKAN_DEVICE_HPP