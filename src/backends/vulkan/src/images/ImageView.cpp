#include "CylinderBank/vulkan/images/ImageView.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/images/image_helpers.hpp"

#include <utility>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

// =================================================================================================
ImageView::ImageView(
    LogicalDevice const &device, Image const &image, vk::ImageSubresourceRange const &range
)
{
    auto const create_info =
        make_image_view_create_info(image.native(), image.description(), range);

    _native = device.native().createImageView(create_info);
}

// =================================================================================================
ImageView &ImageView::operator=(ImageView &&rhs) noexcept
{
    if(this != &rhs)
    {
        _native.clear();
        _native = std::exchange(rhs._native, VK_NULL_HANDLE);
    }

    return *this;
}

} // namespace cb::vulkan