#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"

#include "CylinderBank/vulkan/RequestedExtensions.hpp"
#include "CylinderBank/vulkan/api_version.hpp"
#include "CylinderBank/vulkan/devices/physical_device_features.hpp"
#include "CylinderBank/vulkan/devices/physical_device_queues.hpp"

#include <cstdint>
#include <expected>
#include <optional>
#include <utility>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

// ================================================================================================
[[nodiscard]]
std::expected<PhysicalDevicePlan, PhysicalDeviceRejection>
evaluate_physical_device(PhysicalDeviceCapabilities const &capabilities,
                         PhysicalDeviceRequests const &requests,
                         std::uint32_t const instance_api_version,
                         bool const require_presentation)
{
    auto const version =
        negotiate_api_version(capabilities.api_version, instance_api_version);

    if(!version)
    {
        return std::unexpected(PhysicalDeviceRejection::UnsupportedApiVersion);
    }

    auto graphics_queue_family_index = select_graphics_queue_family(capabilities.queue_families);

    if(!graphics_queue_family_index)
    {
        return std::unexpected(PhysicalDeviceRejection::MissingGraphicsQueue);
    }

    std::optional<std::uint32_t> present_queue_family_index;

    if(require_presentation)
    {
        if(!capabilities.presentation)
        {
            return std::unexpected(PhysicalDeviceRejection::MissingPresentationCapabilities);
        }

        auto const &presentation = *capabilities.presentation;

        auto const queue_families =
            select_presentation_queue_families(capabilities.queue_families,
                                               presentation.queue_support);

        if(!queue_families)
        {
            return std::unexpected(PhysicalDeviceRejection::MissingPresentQueue);
        }

        if(!presentation.has_surface_formats)
        {
            return std::unexpected(PhysicalDeviceRejection::MissingSurfaceFormats);
        }

        if(!presentation.has_present_modes)
        {
            return std::unexpected(PhysicalDeviceRejection::MissingPresentModes);
        }

        graphics_queue_family_index = queue_families->graphics_index;
        present_queue_family_index = queue_families->present_index;
    }

    auto const features =
        negotiate_physical_device_features(capabilities.features, requests.features);

    if(!features)
    {
        return std::unexpected(PhysicalDeviceRejection::MissingRequiredFeature);
    }

    auto requested_extensions = requests.extensions;

    if(require_presentation)
    {
        requested_extensions.required.emplace_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    }

    auto extensions =
        negotiate_extensions(capabilities.extensions, requested_extensions);

    if(!extensions)
    {
        return std::unexpected(PhysicalDeviceRejection::MissingRequiredExtension);
    }

    return PhysicalDevicePlan {
        .api_version = *version,
        .graphics_queue_family_index = *graphics_queue_family_index,
        .present_queue_family_index = present_queue_family_index,
        .features = *features,
        .extensions = std::move(*extensions),
    };
}

} // namespace cb::vulkan