#include "CylinderBank/vulkan/images/image_helpers.hpp"

namespace cb::vulkan
{

// =================================================================================================
void validate_image_desc(ImageDesc const &desc)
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

// =================================================================================================
[[nodiscard]]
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

} // namespace cb::vulkan