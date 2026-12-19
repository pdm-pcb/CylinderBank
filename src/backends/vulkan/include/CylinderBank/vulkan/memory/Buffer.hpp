#ifndef CYLINDERBANK_VULKAN_MEMORY_BUFFER_HPP
#define CYLINDERBANK_VULKAN_MEMORY_BUFFER_HPP

#include "CylinderBank/vulkan/memory/memory_access.hpp"

#include <vulkan/vulkan.hpp>
#include <vk_mem_alloc.h>
#include <cstddef>
#include <span>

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
    Buffer(MemoryAllocator const &&, Config const &) = delete;
    Buffer() = delete;

    ~Buffer() noexcept;

    Buffer(Buffer const &) = delete;
    Buffer(Buffer &&rhs) noexcept;

    Buffer & operator=(Buffer const &) = delete;
    Buffer & operator=(Buffer &&rhs) noexcept;

    // Caller must ensure no conflicting GPU access to the written range is
    // pending
    void write_from(std::span<std::byte const> source,
                    vk::DeviceSize offset = 0U) const;

    // Caller must establish visibility and completion of relevant GPU writes
    // before reading
    void read_into(std::span<std::byte> destination,
                   vk::DeviceSize offset = 0U) const;

    [[nodiscard]] auto handle() const noexcept
    {
        return vk::Buffer(_native);
    }

    [[nodiscard]] auto size() const noexcept
    {
        return _size;
    }

private:
    ::VkBuffer _native { VK_NULL_HANDLE };

    MemoryAllocator const *_allocator { nullptr };
    ::VmaAllocation _allocation { nullptr };

    vk::DeviceSize _size { 0U };
    MemoryAccess _access { MemoryAccess::DevicePreferred };

    void _release() noexcept;
};

}

#endif // CYLINDERBANK_VULKAN_MEMORY_BUFFER_HPP