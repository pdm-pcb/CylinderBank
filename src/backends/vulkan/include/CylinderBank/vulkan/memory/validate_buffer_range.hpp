#ifndef CYLINDERBANK_VULKAN_MEMORY_VALIDATE_RANGE_HPP
#define CYLINDERBANK_VULKAN_MEMORY_VALIDATE_RANGE_HPP

#include <vulkan/vulkan.hpp>
#include <stdexcept>

namespace cb::vulkan
{

constexpr void validate_buffer_range(vk::DeviceSize const buffer_size,
                                     vk::DeviceSize const offset,
                                     vk::DeviceSize const count)
{
    if (offset > buffer_size || count > buffer_size - offset)
    {
        throw std::out_of_range { "Buffer access exceeds allocation range." };
    }
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_MEMORY_VALIDATE_RANGE_HPP