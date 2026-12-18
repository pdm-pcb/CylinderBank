#ifndef CYLINDERBANK_MOCK_PHYSICAL_DEVICE_HPP
#define CYLINDERBANK_MOCK_PHYSICAL_DEVICE_HPP

#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"

#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

[[nodiscard]] inline PhysicalDeviceCapabilities mock_physical_device()
{
    return {
        .name = "Test GPU",
        .api_version = vk::ApiVersion14,
        .type = vk::PhysicalDeviceType::eDiscreteGpu,
        .features = {
            .sync2 = true,
            .dynamic_rendering = true,
        },
        .queue_families = {
            {
                .queueFlags = vk::QueueFlagBits::eGraphics,
                .queueCount = 1U,
            }
        },
        .extensions =  { },
    };
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_MOCK_PHYSICAL_DEVICE_HPP
