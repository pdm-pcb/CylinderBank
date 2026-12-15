#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"

#include "CylinderBank/vulkan/api_version.hpp"
#include "CylinderBank/vulkan/devices/device_queues.hpp"
#include "CylinderBank/vulkan/RequestedExtensions.hpp"
#include "CylinderBank/vulkan/devices/physical_device_features.hpp"

#include <cstdint>
#include <expected>

namespace cb::vulkan
{

[[nodiscard]]
std::expected<PhysicalDevicePlan, PhysicalDeviceRejection>
evaluate_physical_device(PhysicalDeviceCapabilities const &capabilities,
                         PhysicalDeviceRequests const &requests,
                         std::uint32_t const instance_api_version)
{
    auto const version = negotiate_api_version(
        capabilities.api_version,
        instance_api_version
    );

    if (!version)
    {
        return std::unexpected(PhysicalDeviceRejection::UnsupportedApiVersion);
    }

    auto const graphics_queue_family_index =
        select_graphics_queue_family(capabilities.queue_families);

    if (!graphics_queue_family_index)
    {
        return std::unexpected(PhysicalDeviceRejection::MissingGraphicsQueue);
    }

    auto const features = negotiate_physical_device_features(
        capabilities.features,
        requests.features
    );

    if (!features)
    {
        return std::unexpected(PhysicalDeviceRejection::MissingRequiredFeature);
    }

    auto const extensions = negotiate_extensions(
        capabilities.extensions,
        requests.extensions
    );

    if (!extensions)
    {
        return std::unexpected(PhysicalDeviceRejection::MissingRequiredExtension);
    }

    return PhysicalDevicePlan {
        .api_version = *version,
        .graphics_queue_family_index = *graphics_queue_family_index,
        .features = *features,
        .extensions = *extensions,
    };
}

} // namespace cb::vulkan