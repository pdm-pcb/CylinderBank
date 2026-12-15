#ifndef CYLINDERBANK_VULKAN_MEMORY_MEMORY_ACCESS_HPP
#define CYLINDERBANK_VULKAN_MEMORY_MEMORY_ACCESS_HPP

#include <vk_mem_alloc.h>
#include <cstdint>
#include <stdexcept>

namespace cb::vulkan
{

enum class MemoryAccess : uint8_t
{
    DevicePreferred,
    Upload,
    Readback
};

[[nodiscard]] constexpr
::VmaAllocationCreateInfo make_allocation_info(MemoryAccess const access)
{
    ::VmaAllocationCreateInfo info { };

    switch (access)
    {
    case MemoryAccess::DevicePreferred:
        info.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
        break;

    case MemoryAccess::Upload:
        info.usage = VMA_MEMORY_USAGE_AUTO;
        info.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
        break;

    case MemoryAccess::Readback:
        info.usage = VMA_MEMORY_USAGE_AUTO;
        info.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
        break;

    default:
        throw std::invalid_argument { "Unknown memory access policy." };
    }

    return info;
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_MEMORY_MEMORY_ACCESS_HPP