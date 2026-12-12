#include "CylinderBank/vulkan/memory/Buffer.hpp"

#include "CylinderBank/vulkan/memory/MemoryAllocator.hpp"

namespace cb::vulkan
{

// =============================================================================
Buffer::Buffer(MemoryAllocator const &allocator, Config const &config) :
    _allocator { allocator },
    _size      { config.size },
    _access    { config.access }
{
    if (_size == 0U)
    {
        throw std::invalid_argument { "Buffer size must be greater than zero." };
    }

    if (!config.usage)
    {
        throw std::invalid_argument { "Buffer usage must not be empty." };
    }

    VkBufferCreateInfo const buffer_info {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = _size,
        .usage = static_cast<VkBufferUsageFlags>( config.usage ),
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };

    auto const allocation_info = make_allocation_info(_access);

    auto const result = ::vmaCreateBuffer(
        _allocator.native(),
        &buffer_info,
        &allocation_info,
        &_native,
        &_allocation,
        nullptr
    );

    if (result != VK_SUCCESS)
    {
        throw std::runtime_error {
            "Failed to create Vulkan buffer: "
            + vk::to_string(static_cast<vk::Result>(result))
        };
    }
}

// =============================================================================
Buffer::~Buffer() noexcept
{
    ::vmaDestroyBuffer(_allocator.native(), _native, _allocation);
}

}
