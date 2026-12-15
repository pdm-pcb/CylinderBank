#ifndef CYLINDERBANK_VULKAN_IMAGES_IMAGE_HELPERS_HPP
#define CYLINDERBANK_VULKAN_IMAGES_IMAGE_HELPERS_HPP

#include "CylinderBank/vulkan/images/ImageDesc.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"

#include <vulkan/vulkan.hpp>
#include <algorithm>
#include <bit>
#include <cstdint>
#include <stdexcept>

namespace cb::vulkan
{

[[nodiscard]] constexpr
std::uint32_t max_mip_levels(vk::Extent2D const &extent) noexcept
{
    if(extent.width == 0U || extent.height == 0U)
    {
        return 0U;
    }

    return std::bit_width(std::max(extent.width, extent.height));
}

constexpr void validate_image_desc(ImageDesc const &desc)
{
    if(desc.extent.width == 0U || desc.extent.height == 0U)
    {
        throw std::invalid_argument { "Image cannot have zero width or height." };
    }

    if(desc.format == vk::Format::eUndefined)
    {
        throw std::invalid_argument { "Image format cannot be undefined." };
    }

    if(desc.usage == vk::ImageUsageFlags { })
    {
        throw std::invalid_argument { "Image usage flags cannot be empty." };
    }

    if(desc.mip_levels == 0U)
    {
        throw std::invalid_argument { "Image cannot have zero mip levels." };
    }

    if(desc.array_layers == 0U)
    {
        throw std::invalid_argument { "Image cannot have zero array layers." };
    }

    if(desc.mip_levels > max_mip_levels({ desc.extent.width, desc.extent.height }))
    {
        throw std::invalid_argument { "Image mip levels exceed image extent." };
    }
}

[[nodiscard]] constexpr
vk::ImageCreateInfo make_image_create_info(ImageDesc const &desc)
{
    validate_image_desc(desc);

    return {
        .imageType = vk::ImageType::e2D,
        .format = desc.format,
        .extent = { .width = desc.extent.width, .height = desc.extent.height, .depth = 1U },
        .mipLevels = desc.mip_levels,
        .arrayLayers = desc.array_layers,
        .samples = vk::SampleCountFlagBits::e1,
        .tiling = vk::ImageTiling::eOptimal,
        .usage = desc.usage,
        .sharingMode = vk::SharingMode::eExclusive,
        .initialLayout = vk::ImageLayout::eUndefined,
    };
}

[[nodiscard]] constexpr
vk::ImageViewCreateInfo make_image_view_create_info(vk::Image const image,
                                                    ImageDesc const &desc,
                                                    vk::ImageSubresourceRange const &range)
{
    validate_subresource_range(desc, range);

    return {
        .image = image,
        .viewType = range.layerCount > 1U
            ? vk::ImageViewType::e2DArray
            : vk::ImageViewType::e2D,
        .format = desc.format,
        .components = { },
        .subresourceRange = range,
    };
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_IMAGES_IMAGE_HELPERS_HPP