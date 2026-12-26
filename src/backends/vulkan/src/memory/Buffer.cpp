#include "CylinderBank/vulkan/memory/Buffer.hpp"

#include "CylinderBank/vulkan/memory/MemoryAllocator.hpp"
#include "CylinderBank/vulkan/memory/validate_buffer_range.hpp"
#include "CylinderBank/vulkan/memory/make_allocation_info.hpp"

#include <cstddef>
#include <cstring>
#include <span>
#include <stdexcept>
#include <vk_mem_alloc.h>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

// =================================================================================================
Buffer::Buffer(MemoryAllocator const &allocator, Config const &config) :
    _allocator { &allocator },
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

    ::VkBufferCreateInfo const buffer_info {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0U,
        .size = _size,
        .usage = static_cast<::VkBufferUsageFlags>( config.usage ),
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0U,
        .pQueueFamilyIndices = nullptr,
    };

    auto const allocation_info = make_allocation_info(_access);

    auto const result = ::vmaCreateBuffer(
        _allocator->handle(),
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

// =================================================================================================
Buffer::~Buffer() noexcept
{
    _release();
}

// =================================================================================================
Buffer::Buffer(Buffer &&rhs) noexcept :
    _native     { std::exchange(rhs._native,     VK_NULL_HANDLE) },
    _allocator  { std::exchange(rhs._allocator,  nullptr) },
    _allocation { std::exchange(rhs._allocation, nullptr) },
    _size       { std::exchange(rhs._size,       0U) },
    _access     { std::exchange(rhs._access, MemoryAccess::DevicePreferred) }
{

}

// =================================================================================================
Buffer & Buffer::operator=(Buffer &&rhs) noexcept
{
    if(this != &rhs)
    {
        _release();

        _native     = std::exchange(rhs._native,     VK_NULL_HANDLE);
        _allocator  = std::exchange(rhs._allocator,  nullptr);
        _allocation = std::exchange(rhs._allocation, nullptr);
        _size       = std::exchange(rhs._size,       0U);
        _access     = std::exchange(rhs._access, MemoryAccess::DevicePreferred);
    }

    return *this;
}

// =============================================================================
void Buffer::write_from(std::span<std::byte const> source, vk::DeviceSize offset) const
{
    if (_access != MemoryAccess::Upload)
    {
        throw std::logic_error { "Buffer does not support host writes." };
    }

    if (source.empty())
    {
        return;
    }

    validate_buffer_range(_size, offset, source.size());

    auto const result = ::vmaCopyMemoryToAllocation(
        _allocator->handle(),
        source.data(),
        _allocation,
        offset,
        source.size()
    );

    if (result != VK_SUCCESS)
    {
        throw std::runtime_error {
            "Failed to write from buffer: "
            + vk::to_string(static_cast<vk::Result>(result))
        };
    }
}

// =============================================================================
void Buffer::read_into(std::span<std::byte> destination, vk::DeviceSize offset) const
{
    if (_access != MemoryAccess::Readback)
    {
        throw std::logic_error { "Buffer does not support host reads." };
    }

    if (destination.empty())
    {
        return;
    }

    validate_buffer_range(_size, offset, destination.size());

    auto const result = ::vmaCopyAllocationToMemory(
        _allocator->handle(),
        _allocation,
        offset,
        destination.data(),
        destination.size()
    );

    if (result != VK_SUCCESS)
    {
        throw std::runtime_error {
            "Failed to read into buffer: "
            + vk::to_string(static_cast<vk::Result>(result))
        };
    }
}

// =================================================================================================
void Buffer::_release() noexcept
{
    if (_native)
    {
        ::vmaDestroyBuffer(_allocator->handle(), _native, _allocation);
    }

    _native     = VK_NULL_HANDLE;
    _allocator  = nullptr;
    _allocation = nullptr;
    _size = 0U;
    _access = MemoryAccess::DevicePreferred;
}

}
