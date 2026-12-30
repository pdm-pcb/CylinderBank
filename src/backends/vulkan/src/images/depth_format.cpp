#include "CylinderBank/vulkan/images/depth_format.hpp"

#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"

#include <algorithm>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

namespace
{

// ================================================================================================
[[nodiscard]]
std::vector<DepthFormatSupport>
query_depth_format_support(PhysicalDevice const &physical_device,
                           std::span<vk::Format const> const candidates)
{
    auto const &device = physical_device.native();

    std::vector<DepthFormatSupport> results;
    results.reserve(candidates.size());

    for(auto const candidate : candidates)
    {

        auto const dev_props = device.getFormatProperties(candidate);
        if(!(dev_props.optimalTilingFeatures & vk::FormatFeatureFlagBits::eDepthStencilAttachment))
        {
            continue;
        }

        vk::Extent2D extent { };

        try
        {
            auto const img_props =
                device.getImageFormatProperties(candidate,
                                                vk::ImageType::e2D,
                                                vk::ImageTiling::eOptimal,
                                                vk::ImageUsageFlagBits::eDepthStencilAttachment,
                                                vk::ImageCreateFlagBits { });

            extent.width = img_props.maxExtent.width;
            extent.height = img_props.maxExtent.height;
        }
        catch(vk::FormatNotSupportedError const &)
        {
            continue;
        }

        results.push_back( { .format = candidate, .max_extent = extent });
    }

    return results;
}

}

// ================================================================================================
[[nodiscard]]
std::optional<vk::Format> choose_depth_format(std::span<DepthFormatSupport const> const supported,
                                              vk::Extent2D const extent)
{
    if(supported.empty())
    {
        throw std::invalid_argument("Cannot choose from zero supported depth formats.");
    }

    if(extent.width == 0U || extent.height == 0U)
    {
        throw std::invalid_argument("Extent cannot be zero.");
    }

    for(auto const candidate : depth_format_candidates)
    {
        auto const support_matches_preferred = [&](DepthFormatSupport const &format) -> bool
        {
            return format.format == candidate
               && format.max_extent.width >= extent.width
               && format.max_extent.height >= extent.height;
        };

        if(std::ranges::any_of(supported, support_matches_preferred))
        {
            return candidate;
        }
    }

    return std::nullopt;
}

// ================================================================================================
[[nodiscard]]
std::optional<vk::Format> negotiate_depth_format(PhysicalDevice const &device,
                                                 vk::Extent2D const extent)
{

    auto const supported =
        query_depth_format_support(device, depth_format_candidates);

    return choose_depth_format(supported, extent);
}

} // namespace cb::vulkan