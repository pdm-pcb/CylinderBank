#ifndef CYLINDERBANK_VULKAN_MEMORY_BUFFER_HPP
#define CYLINDERBANK_VULKAN_MEMORY_BUFFER_HPP

#include<vulkan/vulkan.hpp>
#include<vk_mem_alloc.h>

#include "CylinderBank/vulkan/memory/memory_access.hpp"

namespace cb::vulkan
{

class MemoryAllocator;

class Buffer final
{
public:
    struct Config final
    {
        vk::DeviceSize       size { 0U };
        vk::BufferUsageFlags usage { };
        MemoryAccess         access { MemoryAccess::DevicePreferred };
    };

    Buffer(MemoryAllocator const &allocator, Config const &config);
    Buffer(MemoryAllocator const &&, Config const &&) = delete;

    ~Buffer() noexcept;

    Buffer(const Buffer&) = delete;
    Buffer(Buffer &&) = delete;

    Buffer & operator=(const Buffer&) = delete;
    Buffer & operator=(Buffer &&) = delete;

    [[nodiscard]] auto native() const noexcept
    {
        return vk::Buffer(_native);
    }

    [[nodiscard]] auto size() const noexcept
    {
        return _size;
    }

private:
    VkBuffer _native { nullptr };

    MemoryAllocator const &_allocator;
    ::VmaAllocation _allocation { nullptr };

    vk::DeviceSize _size { 0U };
    MemoryAccess _access { MemoryAccess::DevicePreferred };
};

}

#endif // CYLINDERBANK_VULKAN_MEMORY_BUFFER_HPP