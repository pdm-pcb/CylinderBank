#include "CylinderBank/vulkan/commands/CommandPool.hpp"

namespace cb::vulkan
{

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

} // namespace cb::vulkan