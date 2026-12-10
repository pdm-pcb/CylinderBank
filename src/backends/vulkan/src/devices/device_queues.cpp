#include "CylinderBank/vulkan/devices/device_queues.hpp"

namespace cb::vulkan
{

[[nodiscard]]
std::optional<std::uint32_t> select_graphics_family_queue(
    std::span<vk::QueueFamilyProperties const> const families)
{
    for (std::size_t i = 0; i < families.size(); ++i)
    {
        if (families[i].queueFlags & vk::QueueFlagBits::eGraphics
            && families[i].queueCount > 0U)
        {
            return static_cast<std::uint32_t>(i);
        }
    }

    return std::nullopt;
}

} // namespace cb::vulkan