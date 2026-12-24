#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"

#include <cstdint>
#include <stdexcept>
#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

// =============================================================================
CommandPool::CommandPool(LogicalDevice const &device,
                         std::uint32_t const queue_family_index) :
    _device { device },
    _queue_family_index { queue_family_index }
{
    vk::CommandPoolCreateInfo const create_info {
        .flags = { },
        .queueFamilyIndex = _queue_family_index,
    };

    _native = vk::raii::CommandPool {
        _device.native(),
        create_info
    };
}

// =============================================================================
[[nodiscard]]
vk::raii::CommandBuffers CommandPool::allocate_primary_buffers(std::uint32_t const count) const &
{
    if (count == 0U)
    {
        throw std::invalid_argument { "Cannot allocate zero command buffers." };
    }

    vk::CommandBufferAllocateInfo const alloc_info {
        .commandPool = *_native,
        .level = vk::CommandBufferLevel::ePrimary,
        .commandBufferCount = count,
    };

    return { _device.native(), alloc_info };
}

} // namespace cb::vulkan