#ifndef CYLINDERBANK_VULKAN_IMAGES_IMAGEDESC_HPP
#define CYLINDERBANK_VULKAN_IMAGES_IMAGEDESC_HPP

#include <vulkan/vulkan.hpp>
#include <cstdint>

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

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_IMAGES_IMAGEDESC_HPP