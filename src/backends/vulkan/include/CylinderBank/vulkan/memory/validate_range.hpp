#ifndef CYLINDERBANK_VULKAN_MEMORY_VALIDATE_RANGE_HPP
#define CYLINDERBANK_VULKAN_MEMORY_VALIDATE_RANGE_HPP

#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

void validate_range(vk::DeviceSize buffer_size,
                    vk::DeviceSize offset,
                    vk::DeviceSize count);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_MEMORY_VALIDATE_RANGE_HPP