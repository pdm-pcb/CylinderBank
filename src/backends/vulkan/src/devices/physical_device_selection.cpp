#include "CylinderBank/vulkan/devices/physical_device_selection.hpp"
#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vulkan/vulkan.hpp>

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

} // namespace

namespace cb::vulkan
{

[[nodiscard]]
std::optional<PhysicalDeviceSelection>
select_physical_device(std::span<PhysicalDeviceCapabilities const> const devices,
                       PhysicalDeviceRequests const &requests,
                       std::uint32_t const instance_api_version,
                       bool const require_presentation)
{
    std::optional<PhysicalDeviceSelection> best;
    std::pair<std::uint32_t, std::uint32_t> best_rank { };

    for(std::size_t i = 0; i < devices.size(); ++i)
    {
        auto plan = evaluate_physical_device(devices[i],
                                             requests,
                                             instance_api_version,
                                             require_presentation);

        if(!plan)
        {
            continue;
        }

        auto const rank = std::pair {
            rank_device_type(devices[i].type),
            plan->api_version,
        };

        if(!best || rank > best_rank)
        {
            best_rank = rank;
            best = PhysicalDeviceSelection {
                .index = i,
                .plan = std::move(*plan),
            };
        }
    }

    return best;
}

} // namespace cb::vulkan