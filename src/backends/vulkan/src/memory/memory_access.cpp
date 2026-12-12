#include "CylinderBank/vulkan/memory/memory_access.hpp"

#include <stdexcept>

namespace cb::vulkan
{

// =============================================================================
[[nodiscard]]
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