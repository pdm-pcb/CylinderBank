#ifndef CYLINDERBANK_VULKAN_MEMORY_MEMORY_ACCESS_HPP
#define CYLINDERBANK_VULKAN_MEMORY_MEMORY_ACCESS_HPP

#include <cstdint>

namespace cb::vulkan
{

enum class MemoryAccess : uint8_t
{
    DevicePreferred,
    Upload,
    Readback
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_MEMORY_MEMORY_ACCESS_HPP