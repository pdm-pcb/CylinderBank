#ifndef CYLINDERBANK_VULKAN_DEVICES_DEVICE_QUEUES_HPP
#define CYLINDERBANK_VULKAN_DEVICES_DEVICE_QUEUES_HPP

#include <vulkan/vulkan_raii.hpp>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace cb::vulkan
{

[[nodiscard]] constexpr
std::optional<std::uint32_t> select_graphics_queue_family(
    std::span<vk::QueueFamilyProperties const> const families) noexcept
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

#endif // CYLINDERBANK_VULKAN_DEVICES_DEVICE_QUEUES_HPP