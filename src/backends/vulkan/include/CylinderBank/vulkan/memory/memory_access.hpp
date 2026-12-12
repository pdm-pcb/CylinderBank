#ifndef CYLINDERBANK_VULKAN_MEMORY_MEMORY_ACCESS_HPP
#define CYLINDERBANK_VULKAN_MEMORY_MEMORY_ACCESS_HPP

#include <vk_mem_alloc.h>

namespace cb::vulkan
{

enum class MemoryAccess : uint8_t
{
    DevicePreferred,
    Upload,
    Readback
};

[[nodiscard]]
::VmaAllocationCreateInfo make_allocation_info(MemoryAccess access);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_MEMORY_MEMORY_ACCESS_HPP