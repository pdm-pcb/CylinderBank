#ifndef CYLINDERBANK_VULKAN_IMAGES_IMAGE_HELPERS_HPP
#define CYLINDERBANK_VULKAN_IMAGES_IMAGE_HELPERS_HPP

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

struct ImageDesc final
{
    vk::Extent2D extent { };
    vk::Format format { vk::Format::eUndefined };
    vk::ImageUsageFlags usage { };
    std::uint32_t mip_levels { 1U };
    std::uint32_t array_layers { 1U };
};

[[nodiscard]] constexpr
std::uint32_t max_mip_levels(vk::Extent2D const &extent) noexcept
{
    if(extent.width == 0U || extent.height == 0U)
    {
        return 0U;
    }

    return std::bit_width(std::max(extent.width, extent.height));
}

void validate_image_desc(ImageDesc const &desc);

[[nodiscard]]
vk::ImageCreateInfo make_image_create_info(ImageDesc const &desc);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_IMAGES_IMAGE_HELPERS_HPP