#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"

#include "CylinderBank/vulkan/Instance.hpp"
#include "CylinderBank/vulkan/api_version.hpp"
#include "CylinderBank/vulkan/devices/physical_device_selection.hpp"
#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"

#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

namespace
{

// =============================================================================
PhysicalDeviceCapabilities discover_capabilities(
    vk::raii::PhysicalDevice const &device,
    std::uint32_t const instance_api_version)
{
    auto const properties = device.getProperties();

    PhysicalDeviceCapabilities capabilities {
        .name = properties.deviceName.data(),
        .api_version = properties.apiVersion,
        .type = properties.deviceType,
    };

    auto const api_version = negotiate_api_version(
        capabilities.api_version,
        instance_api_version
    );

    if (!api_version)
    {
        return capabilities;
    }

    auto const features = device.getFeatures2<
        vk::PhysicalDeviceFeatures2,
        vk::PhysicalDeviceVulkan13Features
    >();

    auto const &features_10 =
        features.get<vk::PhysicalDeviceFeatures2>().features;

    auto const &features_13 =
        features.get<vk::PhysicalDeviceVulkan13Features>();

    capabilities.features = {
        .fill_mode_nonsolid = features_10.fillModeNonSolid  == vk::True,
        .sampler_anisotropy = features_10.samplerAnisotropy == vk::True,
        .sync2              = features_13.synchronization2  == vk::True,
        .dynamic_rendering  = features_13.dynamicRendering  == vk::True
    };

    capabilities.queue_families = device.getQueueFamilyProperties();

    for (auto const &extension :
         device.enumerateDeviceExtensionProperties())
    {
        capabilities.extensions.emplace_back(
            extension.extensionName.data()
        );
    }

    return capabilities;
}

}

// =============================================================================
PhysicalDevice::PhysicalDevice(Instance const &instance,
                               PhysicalDeviceRequests const &requirements) :
    _instance { instance}
{
    auto devices = _instance.native().enumeratePhysicalDevices();
    std::vector<PhysicalDeviceCapabilities> capabilities;
    capabilities.reserve(devices.size());

    for (auto const &device : devices)
    {
        capabilities.emplace_back(
            discover_capabilities(device, _instance.api_version())
        );
    }

    auto selection = select_physical_device(
        capabilities,
        requirements,
        _instance.api_version()
    );

    if (!selection)
    {
        throw std::runtime_error {
            "No suitable Vulkan physical device found."
        };
    }

    _native = std::move(devices[selection->index]);
    _plan = std::move(selection->plan);
}

} // namespace cb::vulkan