#ifndef CYLINDERBANK_VULKAN_DEVICES_DEVICE_QUEUES_HPP
#define CYLINDERBANK_VULKAN_DEVICES_DEVICE_QUEUES_HPP

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

[[nodiscard]]
std::optional<std::uint32_t> select_graphics_family_queue(
    std::span<vk::QueueFamilyProperties const> families
);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_DEVICE_QUEUES_HPP