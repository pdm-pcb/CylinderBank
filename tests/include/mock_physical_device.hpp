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
        .queue_families = {
            {
                .queueFlags = vk::QueueFlagBits::eGraphics,
                .queueCount = 1U,
            }
        },
        .features = {
            .sync2 = true,
            .dynamic_rendering = true,
        },
        .extensions =  { },
    };
}

[[nodiscard]] inline PhysicalDeviceCapabilities mock_presentable_physical_device()
{
    auto device = mock_physical_device();

    device.presentation = PresentationCapabilities {
        .queue_support = { vk::True },
        .has_surface_formats = true,
        .has_present_modes = true,
    };

    device.extensions.emplace_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);

    return device;
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_MOCK_PHYSICAL_DEVICE_HPP
