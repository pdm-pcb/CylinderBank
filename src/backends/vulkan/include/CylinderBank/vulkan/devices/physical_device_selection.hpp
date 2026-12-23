#ifndef CYLINDERBANK_VULKAN_DEVICE_PHYSICAL_DEVICE_SELECTION_HPP
#define CYLINDERBANK_VULKAN_DEVICE_PHYSICAL_DEVICE_SELECTION_HPP

#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"

#include <vulkan/vulkan_raii.hpp>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>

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
    PhysicalDeviceRequests const &requests,
    std::uint32_t instance_api_version,
    bool require_presentation = false);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICE_PHYSICAL_DEVICE_SELECTION_HPP