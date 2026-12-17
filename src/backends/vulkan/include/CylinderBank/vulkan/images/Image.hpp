#ifndef CYLINDERBANK_VULKAN_IMAGES_IMAGE_HPP
#define CYLINDERBANK_VULKAN_IMAGES_IMAGE_HPP

#include "CylinderBank/vulkan/images/image_helpers.hpp"
#include "CylinderBank/vulkan/images/ImageDesc.hpp"

#include <vulkan/vulkan_raii.hpp>
#include <vk_mem_alloc.h>

namespace cb::vulkan
{

class MemoryAllocator;

class Image final
{
public:
    Image(MemoryAllocator const &allocator, ImageDesc const &desc);

    // Caller must ensure all pending GPU operations that reference this image
    // are complete before allowing the image to be destroyed
    ~Image() noexcept;

    Image(Image const &) = delete;
    Image(Image &&rhs) noexcept;

    Image & operator=(Image const &) = delete;
    Image(MemoryAllocator const &&, ImageDesc const &) = delete;

    // As above, this move operator will destroy an existing image if it has
    // one, so all pending GPU operations that reference it must be allowed
    // to complete before moving something else in
    Image & operator=(Image &&rhs) noexcept;

    [[nodiscard]] auto native() const noexcept
    {
        return _native;
    }

    [[nodiscard]] auto const & description() const noexcept
    {
        return _desc;
    }

private:
    VkImage _native { VK_NULL_HANDLE };

    MemoryAllocator const *_allocator { nullptr };
    ::VmaAllocation _allocation { nullptr };

    ImageDesc _desc { };

    void _release() noexcept;
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_IMAGES_IMAGE_HPP