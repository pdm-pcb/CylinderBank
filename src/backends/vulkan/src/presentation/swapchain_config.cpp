#include "CylinderBank/vulkan/presentation/swapchain_config.hpp"

#include <algorithm>
#include <limits>
#include <optional>
#include <functional>
#include <vulkan/vulkan.hpp>

namespace
{

// ================================================================================================
[[nodiscard]]
std::optional<vk::Extent2D> choose_extent(vk::SurfaceCapabilitiesKHR const &capabilities,
                                          vk::Extent2D const requested_extent)
{
    if(requested_extent.width == 0U || requested_extent.height == 0U)
    {
        return std::nullopt;
    }

    auto constexpr unspecified = std::numeric_limits<std::uint32_t>::max();

    auto extent = capabilities.currentExtent;

    if(extent.width == unspecified)
    {
        extent = vk::Extent2D {
            .width = std::clamp(requested_extent.width,
                                capabilities.minImageExtent.width,
                                capabilities.maxImageExtent.width),
            .height = std::clamp(requested_extent.height,
                                 capabilities.minImageExtent.height,
                                 capabilities.maxImageExtent.height),
        };
    }

    if(extent.width == 0U || extent.height == 0U)
    {
        return std::nullopt;
    }

    return extent;
}

}

namespace cb::vulkan
{

// ================================================================================================
[[nodiscard]]
std::expected<SwapchainConfig, SwapchainRejection>
choose_swapchain_config(vk::SurfaceCapabilitiesKHR const &capabilities,
                        std::span<vk::SurfaceFormatKHR const> surface_formats,
                        std::span<vk::PresentModeKHR const> present_modes,
                        vk::Extent2D requested_extent)
{
    SwapchainConfig config { };

    // --------------------------------------------------------------------------------------------
    // Run through the surface formats, choosing the best match to BGRA sRGB nonlinear
    auto const rank_surface_format = [](vk::SurfaceFormatKHR const &format)
    {
        if(format.colorSpace != vk::ColorSpaceKHR::eSrgbNonlinear)
        {
            return 3;
        }

        switch(format.format)
        {
            case vk::Format::eB8G8R8A8Srgb: return 0;
            case vk::Format::eR8G8B8A8Srgb: return 1;
            default:                        return 2;
        }

    };

    auto const selected_format =
        std::ranges::min_element(surface_formats,
                                 std::ranges::less{ },
                                 rank_surface_format);

    if(selected_format == surface_formats.end())
    {
        return std::unexpected(SwapchainRejection::MissingSurfaceFormats);
    }

    config.surface_format = *selected_format;

    // --------------------------------------------------------------------------------------------
    // Make sure the requested extent fits
    auto const possible_extent = choose_extent(capabilities, requested_extent);

    if(!possible_extent)
    {
        return std::unexpected(SwapchainRejection::UnavailableExtent);
    }

    config.extent = *possible_extent;

    // --------------------------------------------------------------------------------------------
    // Make sure the image count fits
    auto constexpr preferred_image_count = 3U;

    auto const maximum = capabilities.maxImageCount == 0U
        ? std::numeric_limits<std::uint32_t>::max()
        : capabilities.maxImageCount;

    config.min_image_count = std::clamp(preferred_image_count,
                                        capabilities.minImageCount,
                                        maximum);

    // --------------------------------------------------------------------------------------------
    // Strictly require FIFO presentation
    if(!std::ranges::contains(present_modes, vk::PresentModeKHR::eFifo))
    {
        return std::unexpected(SwapchainRejection::MissingFifoPresentMode);
    }

    // ---------------------------------------------------------------------------------------------
    // Prefer opaque window compositing, but if we must choose something else...
    std::array constexpr preferred_modes {
        vk::CompositeAlphaFlagBitsKHR::eOpaque,
        vk::CompositeAlphaFlagBitsKHR::ePreMultiplied,
        vk::CompositeAlphaFlagBitsKHR::ePostMultiplied,
        vk::CompositeAlphaFlagBitsKHR::eInherit,
    };

    auto const supported = capabilities.supportedCompositeAlpha;

    auto const selected_mode = std::ranges::find_if(
        preferred_modes,
        [supported](auto mode)
        {
            return static_cast<bool>(supported & mode);
        }
    );

    if(selected_mode == preferred_modes.end())
    {
        return std::unexpected(SwapchainRejection::MissingCompositeAlphaMode);
    }

    config.composite_alpha = *selected_mode;

    // --------------------------------------------------------------------------------------------
    // Ask the compositor to do the rotation if it can
    config.pre_transform =
        (capabilities.supportedTransforms & vk::SurfaceTransformFlagBitsKHR::eIdentity)
            ? vk::SurfaceTransformFlagBitsKHR::eIdentity
            : capabilities.currentTransform;

    // --------------------------------------------------------------------------------------------
    // Gotta be able to write to the swapchain image
    if(!(capabilities.supportedUsageFlags & vk::ImageUsageFlagBits::eColorAttachment))
    {
        return std::unexpected(SwapchainRejection::UnsupportedColorAttachmentUsage);
    }

    return config;
}

} // namespace cb::vulkan
