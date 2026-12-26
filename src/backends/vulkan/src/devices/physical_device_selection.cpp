#include "CylinderBank/vulkan/devices/physical_device_selection.hpp"
#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"

#include <vulkan/vulkan.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <format>

namespace cb::vulkan
{

namespace
{

constexpr std::uint32_t rank_device_type(vk::PhysicalDeviceType const type) noexcept
{
    switch(type)
    {
    case vk::PhysicalDeviceType::eDiscreteGpu:
        return 4U;
    case vk::PhysicalDeviceType::eIntegratedGpu:
        return 3U;
    case vk::PhysicalDeviceType::eVirtualGpu:
        return 2U;
    case vk::PhysicalDeviceType::eCpu:
        return 1U;

    default:
        return 0U;
    }
}

[[nodiscard]]
std::string describe(PhysicalDeviceFeatureError const error)
{
    switch(error)
    {
    case PhysicalDeviceFeatureError::FillModeNonSolid:
        return "Missing required feature: fillModeNonSolid";

    case PhysicalDeviceFeatureError::SamplerAnisotropy:
        return "Missing required feature: samplerAnisotropy";

    case PhysicalDeviceFeatureError::Sync2:
        return "Missing required feature: synchronization2";

    case PhysicalDeviceFeatureError::DynamicRendering:
        return "Missing required feature: dynamicRendering";
    }

    return "Unknown physical-device feature error";
}

[[nodiscard]]
std::string describe(ExtensionError const &error)
{
    return "Missing required extension: " + error.missing_extension;
}

[[nodiscard]]
std::string describe(ApiVersionError const error)
{
    switch(error)
    {
    case ApiVersionError::UnsupportedVersion:
        return "Unsupported Vulkan API version";
    case ApiVersionError::UnsupportedVariant:
        return "Unsupported Vulkan API variant";
    }
}

[[nodiscard]]
std::string describe(PhysicalDeviceRejection const error)
{
    switch(error)
    {
    case PhysicalDeviceRejection::UnsupportedApiVersion:
        return "Physical device doesn't support required Vulkan API version";
    case PhysicalDeviceRejection::MissingGraphicsQueue:
        return "Physical device is missing graphics queue";
    case PhysicalDeviceRejection::MissingRequiredFeature:
        return "Physical device is missing required features";
    case PhysicalDeviceRejection::MissingRequiredExtension:
        return "Physical device is missing required extensions";
    case PhysicalDeviceRejection::MissingPresentationCapabilities:
        return "Physical device is missing presentation ability";
    case PhysicalDeviceRejection::MissingPresentQueue:
        return "Physical device is missing present queue";
    case PhysicalDeviceRejection::MissingSurfaceFormats:
        return "Physical device does not support compatible surface formats";
    case PhysicalDeviceRejection::MissingPresentModes:
        return "Physical device does not support compatible present modes";
    }
}

} // namespace

// ================================================================================================
[[nodiscard]]
PhysicalDeviceSelectionReport
select_physical_device(std::span<PhysicalDeviceCapabilities const> const devices,
                       PhysicalDeviceRequests const &requests,
                       std::uint32_t const instance_api_version,
                       bool const require_presentation)
{
    PhysicalDeviceSelectionReport report;
    std::pair<std::uint32_t, std::uint32_t> best_rank { };

    for(std::size_t i = 0; i < devices.size(); ++i)
    {
        auto plan = evaluate_physical_device(devices[i],
                                             requests,
                                             instance_api_version,
                                             require_presentation);

        if(!plan)
        {
            report.rejected.push_back({
                .index = i,
                .name = devices[i].name,
                .api_version = devices[i].api_version,
                .error = std::move(plan.error()),
            });

            continue;
        }

        auto const rank = std::pair {
            rank_device_type(devices[i].type),
            plan->api_version,
        };

        if(!report.selected || rank > best_rank)
        {
            best_rank = rank;
            report.selected = PhysicalDeviceSelection {
                .index = i,
                .plan = std::move(*plan),
            };
        }
    }

    return report;
}

// ================================================================================================
[[nodiscard]]
std::string
format_physical_device_rejections(std::span<RejectedPhysicalDevice const> const rejected)
{
    std::string report;

    for(auto const &rejection : rejected)
    {
        auto const description = std::visit(
            [](auto const &error)
            {
                return describe(error);
            },
            rejection.error
        );

        std::format_to(
            std::back_inserter(report),
            "[{}] {} (Vulkan {}.{}.{}):\n    {}\n\n",
            rejection.index,
            vk::versionMajor(rejection.api_version),
            vk::versionMinor(rejection.api_version),
            vk::versionPatch(rejection.api_version),
            rejection.name,
            description
        );
    }

    return report;
}

} // namespace cb::vulkan