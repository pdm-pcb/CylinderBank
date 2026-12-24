#ifndef CYLINDERBANK_MOCK_PRESENTATION_HELPERS_HPP
#define CYLINDERBANK_MOCK_PRESENTATION_HELPERS_HPP

#include "CylinderBank/vulkan/presentation/swapchain_config.hpp"

#include <vector>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

// ===============================================================================================
[[nodiscard]] inline vk::SurfaceCapabilitiesKHR mock_surface_capabilities()
{
    return {
        .minImageCount  = 2U,
        .maxImageCount  = 3U,
        .currentExtent  = { .width = 1024U, .height = 768U },
        .minImageExtent = { .width = 1U,    .height = 1U },
        .maxImageExtent = { .width = 8192U, .height = 8192U },
        .maxImageArrayLayers = 1U,

        .supportedTransforms = vk::SurfaceTransformFlagBitsKHR::eIdentity,
        .currentTransform = vk::SurfaceTransformFlagBitsKHR::eIdentity,

        .supportedCompositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,

        .supportedUsageFlags = vk::ImageUsageFlagBits::eColorAttachment
                               | vk::ImageUsageFlagBits::eTransferDst,
    };
}

// ===============================================================================================
[[nodiscard]] inline std::vector<vk::SurfaceFormatKHR> mock_surface_formats()
{
    return {
        {
            .format = vk::Format::eB8G8R8A8Unorm,
            .colorSpace = vk::ColorSpaceKHR::eSrgbNonlinear,
        },
        {
            .format = vk::Format::eB8G8R8A8Srgb,
            .colorSpace = vk::ColorSpaceKHR::eSrgbNonlinear,
        },
    };
}

// ===============================================================================================
[[nodiscard]] inline std::vector<vk::PresentModeKHR> mock_present_modes()
{
    return {
        vk::PresentModeKHR::eImmediate,
        vk::PresentModeKHR::eMailbox,
        vk::PresentModeKHR::eFifo,
    };
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_MOCK_PRESENTATION_HELPERS_HPP