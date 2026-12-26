#ifndef CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_QUEUES_HPP
#define CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_QUEUES_HPP

#include <vulkan/vulkan_raii.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>
#include <stdexcept>

namespace cb::vulkan
{

struct PresentationQueueFamilies final
{
    std::uint32_t graphics_index;
    std::uint32_t present_index;
};

// ================================================================================================
[[nodiscard]] inline
std::vector<std::uint32_t> unique_queue_families(std::uint32_t const graphics,
                                                 std::optional<std::uint32_t> const present)
{
    if(!present || graphics == *present)
    {
        return { graphics };
    }

    return { graphics, *present };
}

// ================================================================================================
[[nodiscard]] constexpr std::optional<PresentationQueueFamilies>
select_presentation_queue_families(std::span<vk::QueueFamilyProperties const> const families,
                                   std::span<vk::Bool32 const> const presentation_support)
{
    if(families.size() != presentation_support.size())
    {
        throw std::invalid_argument { "Queue family and presentation support counts must match" };
    }

    std::optional<std::uint32_t> graphics_index;
    std::optional<std::uint32_t> present_index;

    for(std::uint32_t i = 0U; i < families.size(); ++i)
    {
        if(families[i].queueCount == 0U)
        {
            continue;
        }

        auto const supports_graphics =
            static_cast<bool>(families[i].queueFlags & vk::QueueFlagBits::eGraphics);

        auto const supports_presentation = presentation_support[i] == vk::Bool32 { true };

        if(supports_graphics && supports_presentation)
        {
            return PresentationQueueFamilies {
                .graphics_index = i,
                .present_index = i,
            };
        }

        if(supports_graphics && !graphics_index)
        {
            graphics_index = i;
        }

        if(supports_presentation && !present_index)
        {
            present_index = i;
        }
    }

    if(graphics_index && present_index)
    {
        return PresentationQueueFamilies {
            .graphics_index = *graphics_index,
            .present_index = *present_index,
        };
    }

    return std::nullopt;
}

// ================================================================================================
[[nodiscard]] constexpr std::optional<std::uint32_t>
select_graphics_queue_family(std::span<vk::QueueFamilyProperties const> const families) noexcept
{
    for(std::size_t i = 0; i < families.size(); ++i)
    {
        if(families[i].queueCount == 0U)
        {
            continue;
        }

        if(families[i].queueFlags & vk::QueueFlagBits::eGraphics && families[i].queueCount > 0U)
        {
            return static_cast<std::uint32_t>(i);
        }
    }

    return std::nullopt;
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_QUEUES_HPP