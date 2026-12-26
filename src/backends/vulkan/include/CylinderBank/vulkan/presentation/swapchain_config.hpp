#ifndef CYLINDERBANK_VULKAN_PRESENTATION_SWAPCHAIN_CONFIG_HPP
#define CYLINDERBANK_VULKAN_PRESENTATION_SWAPCHAIN_CONFIG_HPP

#include <vulkan/vulkan.hpp>

#include <cstdint>
#include <span>
#include <expected>

namespace cb::vulkan
{

struct SwapchainConfig final
{
    vk::SurfaceFormatKHR surface_format { };
    vk::Extent2D extent { };
    std::uint32_t min_image_count { 0U };
    vk::PresentModeKHR present_mode { vk::PresentModeKHR::eFifo };
    vk::CompositeAlphaFlagBitsKHR composite_alpha { vk::CompositeAlphaFlagBitsKHR::eOpaque };
    vk::SurfaceTransformFlagBitsKHR pre_transform { vk::SurfaceTransformFlagBitsKHR::eIdentity };
};

enum class SwapchainRejection : std::uint8_t
{
    MissingSurfaceFormats,
    UnavailableExtent,
    MissingFifoPresentMode,
    UnsupportedColorAttachmentUsage,
    MissingCompositeAlphaMode,
};

[[nodiscard]]
std::expected<SwapchainConfig, SwapchainRejection>
choose_swapchain_config(vk::SurfaceCapabilitiesKHR const &capabilities,
                        std::span<vk::SurfaceFormatKHR const> surface_formats,
                        std::span<vk::PresentModeKHR const> present_modes,
                        vk::Extent2D requested_extent);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_PRESENTATION_SWAPCHAIN_CONFIG_HPP