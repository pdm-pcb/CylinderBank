#ifndef CYLINDERBANK_VULKAN_IMAGES_IMAGE_DESC_HPP
#define CYLINDERBANK_VULKAN_IMAGES_IMAGE_DESC_HPP

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

struct ImageDesc final
{
    vk::Extent3D extent { };
    vk::Format format { vk::Format::eUndefined };
    vk::ImageUsageFlags usage { };
    std::uint32_t mip_levels { 1U };
    std::uint32_t array_layers { 1U };
};

[[nodiscard]]
std::uint32_t max_mip_levels(vk::Extent2D const &extent) noexcept;

void validate_image_desc(ImageDesc const &desc);

[[nodiscard]]
vk::ImageCreateInfo make_image_create_info(ImageDesc const &desc);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_IMAGES_IMAGE_DESC_HPP