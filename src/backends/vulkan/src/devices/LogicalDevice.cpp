#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"

#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "CylinderBank/vulkan/devices/device_feature_chain.hpp"

#include <cstdint>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

// =============================================================================
LogicalDevice::LogicalDevice(PhysicalDevice const &physical_device) :
    _physical_device { physical_device }
{
    auto const &plan = _physical_device.plan();

    float constexpr queue_priority = 1.0f;

    vk::DeviceQueueCreateInfo const queue_create_info {
        .queueFamilyIndex = plan.graphics_queue_family_index,
        .queueCount = 1U,
        .pQueuePriorities = &queue_priority,
    };

    auto const feature_chain = make_device_feature_chain(plan.features);

    std::vector<char const *> extension_names;
    extension_names.reserve(plan.extensions.size());

    for (auto const &extension : plan.extensions)
    {
        extension_names.emplace_back(extension.c_str());
    }

    vk::DeviceCreateInfo device_create_info {
        .pNext = &feature_chain.get<vk::PhysicalDeviceFeatures2>(),

        .queueCreateInfoCount = 1U,
        .pQueueCreateInfos = &queue_create_info,

        .enabledExtensionCount = static_cast<uint32_t>(extension_names.size()),
        .ppEnabledExtensionNames = extension_names.data(),

        .pEnabledFeatures = nullptr,
    };

    _native = vk::raii::Device {
        _physical_device.native(),
        device_create_info,
    };

    _graphics_queue_family_index = plan.graphics_queue_family_index;

    _graphics_queue = vk::raii::Queue {
        _native,
        _graphics_queue_family_index,
        0U
    };

    _api_version = plan.api_version;

}

} // namespace cb::vulkan
