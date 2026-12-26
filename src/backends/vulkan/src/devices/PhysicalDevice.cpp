#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"

#include "CylinderBank/vulkan/Instance.hpp"
#include "CylinderBank/vulkan/api_version.hpp"
#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"
#include "CylinderBank/vulkan/devices/physical_device_selection.hpp"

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
PhysicalDeviceCapabilities discover_capabilities(vk::raii::PhysicalDevice const &device,
                                                 std::uint32_t const instance_api_version,
                                                 vk::SurfaceKHR surface)
{
    auto const properties = device.getProperties();

    PhysicalDeviceCapabilities capabilities {
        .name = properties.deviceName.data(),
        .api_version = properties.apiVersion,
        .type = properties.deviceType,
    };

    auto const api_version =
        negotiate_api_version(capabilities.api_version, instance_api_version);

    if(!api_version)
    {
        return capabilities;
    }

    auto const features =
        device.getFeatures2<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan13Features>();

    auto const &features_10 = features.get<vk::PhysicalDeviceFeatures2>().features;

    auto const &features_13 = features.get<vk::PhysicalDeviceVulkan13Features>();

    capabilities.features = {
        .fill_mode_nonsolid = features_10.fillModeNonSolid  == vk::True,
        .sampler_anisotropy = features_10.samplerAnisotropy == vk::True,
        .sync2              = features_13.synchronization2  == vk::True,
        .dynamic_rendering  = features_13.dynamicRendering  == vk::True,
    };

    capabilities.queue_families = device.getQueueFamilyProperties();

    if(surface)
    {
        PresentationCapabilities presentation;

        presentation.queue_support.resize(capabilities.queue_families.size(), vk::False);

        for(std::size_t i = 0U; i < capabilities.queue_families.size(); ++i)
        {
            if(capabilities.queue_families[i].queueCount == 0U)
            {
                continue;
            }

            presentation.queue_support[i] =
                device.getSurfaceSupportKHR(static_cast<std::uint32_t>(i), surface);
        }

        if(std::ranges::contains(presentation.queue_support, vk::True))
        {
            presentation.has_surface_formats = !device.getSurfaceFormatsKHR(surface).empty();

            presentation.has_present_modes = !device.getSurfacePresentModesKHR(surface).empty();
        }

        capabilities.presentation = std::move(presentation);
    }

    for(auto const &extension : device.enumerateDeviceExtensionProperties())
    {
        capabilities.extensions.emplace_back(extension.extensionName.data());
    }

    return capabilities;
}

} // namespace

// =============================================================================
PhysicalDevice::PhysicalDevice(Instance const &instance,
                               PhysicalDeviceRequests const &requirements,
                               vk::raii::SurfaceKHR const *surface)
    : _instance { instance }
{
    auto devices = _instance.native().enumeratePhysicalDevices();
    std::vector<PhysicalDeviceCapabilities> capabilities;
    capabilities.reserve(devices.size());

    auto const surface_handle = surface ? **surface : vk::SurfaceKHR { };

    if(surface && !surface_handle)
    {
        throw std::invalid_argument { "Invalid presentation surface" };
    }

    for(auto const &device : devices)
    {
        capabilities.emplace_back(
            discover_capabilities(device, _instance.api_version(), surface_handle));
    }

    auto [selected, rejections] =
        select_physical_device(capabilities,
                               requirements,
                               _instance.api_version(),
                               surface != nullptr);

    if(!selected)
    {
        if(!rejections.empty())
        {
            throw std::runtime_error {
                "No suitable Vulkan physical device found.\n"
                + format_physical_device_rejections(rejections)
            };
        }
        else
        {
            throw std::runtime_error { "No physical Vulkan devices to choose from." };
        }
    }

    _native     = std::move(devices[selected->index]);
    _plan       = std::move(selected->plan);
    _name       = std::move(capabilities[selected->index].name);
    _rejections = std::move(rejections);
}

} // namespace cb::vulkan