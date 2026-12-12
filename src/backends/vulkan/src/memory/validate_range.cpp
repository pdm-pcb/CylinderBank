#include "CylinderBank/vulkan/memory/validate_range.hpp"

namespace cb::vulkan
{

void validate_range(vk::DeviceSize const buffer_size,
                    vk::DeviceSize const offset,
                    vk::DeviceSize const count)
{
    if (offset > buffer_size || count > buffer_size - offset)
    {
        throw std::out_of_range { "Buffer access exceeds allocation range." };
    }
}

} // namespace cb::vulkan