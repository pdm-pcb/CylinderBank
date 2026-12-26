#ifndef CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_EVAL_HPP
#define CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_EVAL_HPP

#include "CylinderBank/vulkan/RequestedExtensions.hpp"
#include "CylinderBank/vulkan/devices/physical_device_features.hpp"
#include "CylinderBank/vulkan/api_version.hpp"

#include <vulkan/vulkan_raii.hpp>

#include <cstdint>
#include <expected>
#include <string>
#include <vector>
#include <optional>
#include <variant>

namespace cb::vulkan
{

struct PresentationCapabilities final
{
    std::vector<vk::Bool32> queue_support;

    bool has_surface_formats { false };
    bool has_present_modes { false };
};

struct PhysicalDeviceCapabilities final
{
    std::string name;

    std::uint32_t api_version { 0U };
    vk::PhysicalDeviceType type { vk::PhysicalDeviceType::eOther };

    std::vector<vk::QueueFamilyProperties> queue_families { };
    std::optional<PresentationCapabilities> presentation { std::nullopt };

    PhysicalDeviceFeatureConfig features { };
    std::vector<std::string> extensions { };
};

struct PhysicalDeviceRequests final
{
    PhysicalDeviceRequestedFeatures features { };
    RequestedExtensions extensions { };
};

struct PhysicalDevicePlan final
{
    std::uint32_t api_version { 0U };

    std::uint32_t graphics_queue_family_index { 0U };
    std::optional<std::uint32_t> present_queue_family_index { std::nullopt };

    PhysicalDeviceFeatureConfig features { };
    std::vector<std::string> extensions { };

};

enum class PhysicalDeviceRejection : std::uint8_t
{
    UnsupportedApiVersion,
    MissingGraphicsQueue,
    MissingRequiredFeature,
    MissingRequiredExtension,
    MissingPresentationCapabilities,
    MissingPresentQueue,
    MissingSurfaceFormats,
    MissingPresentModes,
};

using PhysicalDeviceEvaluationError =
    std::variant<ApiVersionError,
                 PhysicalDeviceFeatureError,
                 ExtensionError,
                 PhysicalDeviceRejection>;

[[nodiscard]]
std::expected<PhysicalDevicePlan, PhysicalDeviceEvaluationError>
evaluate_physical_device(PhysicalDeviceCapabilities const &capabilities,
                         PhysicalDeviceRequests const &requests,
                         std::uint32_t instance_api_version,
                         bool require_presentation = false);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_EVAL_HPP