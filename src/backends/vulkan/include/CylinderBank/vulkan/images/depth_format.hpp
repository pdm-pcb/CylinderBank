#ifndef CYLINDERBANK_VULKAN_IMAGES_DEPTH_FORMAT_HPP
#define CYLINDERBANK_VULKAN_IMAGES_DEPTH_FORMAT_HPP

#include <vulkan/vulkan.hpp>

#include <vector>
#include <array>
#include <optional>

namespace cb::vulkan
{

class PhysicalDevice;

constexpr std::array depth_format_candidates {
    vk::Format::eD32Sfloat,
    vk::Format::eD16Unorm,
};

struct DepthFormatSupport final
{
    vk::Format format { vk::Format::eUndefined };
    vk::Extent2D max_extent { };
};

[[nodiscard]]
std::optional<vk::Format> choose_depth_format(std::span<DepthFormatSupport const> supported,
                                              vk::Extent2D extent);

[[nodiscard]]
std::optional<vk::Format> negotiate_depth_format(PhysicalDevice const &device,
                                                 vk::Extent2D extent);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_IMAGES_DEPTH_FORMAT_HPP