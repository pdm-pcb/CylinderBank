#include "CylinderBank/vulkan/images/ImageView.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"

namespace cb::vulkan
{

// =================================================================================================
ImageView::ImageView(LogicalDevice const &device,
                     Image const &image,
                     vk::ImageSubresourceRange const &range)
{
    vk::ImageViewCreateInfo const create_info {
        .image = image.native(),
        .viewType = range.layerCount > 1U
            ? vk::ImageViewType::e2DArray
            : vk::ImageViewType::e2D,
        .format = image.description().format,
        .components = {},
        .subresourceRange = range,
    };

    validate_subresource_range(image.description(), range);

    _native = device.native().createImageView(create_info);
}

// =================================================================================================
ImageView & ImageView::operator=(ImageView &&rhs) noexcept
{
    if(this != &rhs)
    {
        _native.clear();
        _native = std::exchange(rhs._native, VK_NULL_HANDLE);
    }

    return *this;
}

} // namespace cb::vulkan