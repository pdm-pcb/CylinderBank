#ifndef CYLINDERBANK_VULKAN_IMAGE_IMAGE_SUBRESOURCE_HPP
#define CYLINDERBANK_VULKAN_IMAGE_IMAGE_SUBRESOURCE_HPP

#include "CylinderBank/vulkan/images/ImageDesc.hpp"

#include <vulkan/vulkan.hpp>
#include <stdexcept>

namespace cb::vulkan
{

[[nodiscard]] constexpr
vk::ImageSubresourceRange
full_subresource_range(ImageDesc const &desc, vk::ImageAspectFlags const aspectFlags) noexcept
{
    return vk::ImageSubresourceRange
    {
        .aspectMask = aspectFlags,
        .baseMipLevel = 0U,
        .levelCount = desc.mip_levels,
        .baseArrayLayer = 0U,
        .layerCount = desc.array_layers,
    };
}

constexpr void validate_subresource_range(ImageDesc const &desc,
                                          vk::ImageSubresourceRange const &range)
{
    if(range.levelCount == 0U || range.layerCount == 0U)
    {
        throw std::invalid_argument("Subresource range must not be empty.");
    }

    if(range.baseMipLevel >= desc.mip_levels || range.baseArrayLayer >= desc.array_layers)
    {
        throw std::invalid_argument("Subresource base index exceeds image bounds.");
    }

    if(range.levelCount > (desc.mip_levels - range.baseMipLevel)
       || range.layerCount > (desc.array_layers - range.baseArrayLayer))
    {
        throw std::invalid_argument("Subresource range exceeds image bounds.");
    }

    if(!range.aspectMask)
    {
        throw std::invalid_argument("Subresource aspect mask cannot be empty.");
    }
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_IMAGE_IMAGE_SUBRESOURCE_HPP