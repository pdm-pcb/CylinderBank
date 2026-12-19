#ifndef CYLINDERBANK_VULKAN_MEMORY_MEMORY_ALLOCATOR_HPP
#define CYLINDERBANK_VULKAN_MEMORY_MEMORY_ALLOCATOR_HPP

#include <vk_mem_alloc.h>

namespace cb::vulkan
{

class LogicalDevice;

class MemoryAllocator final
{
public:
    explicit MemoryAllocator(LogicalDevice const &device);
    explicit MemoryAllocator(LogicalDevice const &&) = delete;
    MemoryAllocator() = delete;

    ~MemoryAllocator() noexcept;

    MemoryAllocator(MemoryAllocator const &) = delete;
    MemoryAllocator(MemoryAllocator &&) = delete;

    MemoryAllocator & operator=(MemoryAllocator const &) = delete;
    MemoryAllocator & operator=(MemoryAllocator &&) = delete;

    [[nodiscard]] ::VmaAllocator handle() const noexcept
    {
        return _native;
    }

private:
    ::VmaAllocator _native { nullptr };
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_MEMORY_MEMORY_ALLOCATOR_HPP