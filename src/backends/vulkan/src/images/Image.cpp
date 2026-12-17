#include "CylinderBank/vulkan/images/Image.hpp"

#include "CylinderBank/vulkan/memory/MemoryAllocator.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"
#include "CylinderBank/vulkan/images/ImageDesc.hpp"
#include "CylinderBank/vulkan/images/image_helpers.hpp"

#include <stdexcept>
#include <utility>
#include <vk_mem_alloc.h>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

void sanitizer_backend_probe()
{
    auto allocation = std::make_unique<int[]>(4);

    volatile std::size_t index = 4;
    volatile int * const memory = allocation.get();

    memory[index] = 42;
}

}

namespace cb::vulkan
{

// =================================================================================================
Image::Image(MemoryAllocator const &allocator, ImageDesc const &desc) :
    _allocator { &allocator },
    _desc { desc}
{
    VkImageCreateInfo const image_create_info = make_image_create_info(_desc);
    auto const alloc_create_info = make_allocation_info(MemoryAccess::DevicePreferred);

    auto const result = ::vmaCreateImage(
        _allocator->native(),
        &image_create_info,
        &alloc_create_info,
        &_native,
        &_allocation,
        nullptr
    );

    if (result != VK_SUCCESS)
    {
        throw std::runtime_error {
            "Failed to create Vulkan image: "
            + vk::to_string(static_cast<vk::Result>(result))
        };
    }
}

// =================================================================================================
Image::~Image() noexcept
{
    _release();
}

// =================================================================================================
Image::Image(Image &&rhs) noexcept :
    _native     { std::exchange(rhs._native,     VK_NULL_HANDLE) },
    _allocator  { std::exchange(rhs._allocator,  nullptr) },
    _allocation { std::exchange(rhs._allocation, nullptr) },
    _desc       { rhs._desc }
{

}

// =================================================================================================
Image & Image::operator=(Image &&rhs) noexcept
{
    if(this != &rhs)
    {
        _release();

        _native     = std::exchange(rhs._native,     VK_NULL_HANDLE);
        _allocator  = std::exchange(rhs._allocator,  nullptr);
        _allocation = std::exchange(rhs._allocation, nullptr);
        _desc       = rhs._desc;
    }

    return *this;
}

// =================================================================================================
void Image::_release() noexcept
{
    if (_native)
    {
        ::vmaDestroyImage(
            _allocator->native(),
            _native,
            _allocation
        );
    }

    _native     = VK_NULL_HANDLE;
    _allocator  = nullptr;
    _allocation = nullptr;
}

} //namespace cb::vulkan