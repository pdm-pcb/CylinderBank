#ifndef CYLINDERBANK_VULKAN_DEVICE_PHYSICAL_DEVICE_SELECTION_HPP
#define CYLINDERBANK_VULKAN_DEVICE_PHYSICAL_DEVICE_SELECTION_HPP

#include <vulkan/vulkan_raii.hpp>

#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"

namespace cb::vulkan
{

struct PhysicalDeviceSelection final
{
    std::size_t index { std::numeric_limits<std::size_t>::max() };
    PhysicalDevicePlan plan;
};

[[nodiscard]]
std::optional<PhysicalDeviceSelection> select_physical_device(
    std::span<PhysicalDeviceCapabilities const> devices,
    PhysicalDeviceRequirements const &requirements,
    std::uint32_t instance_api_version
);

} // namespace cb::vulkan

#endif //` CYLINDERBANK_VULKAN_DEVICE_PHYSICAL_DEVICE_SELECTION_HPP