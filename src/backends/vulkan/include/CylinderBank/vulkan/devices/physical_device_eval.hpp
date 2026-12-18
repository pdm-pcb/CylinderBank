#ifndef CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_EVAL_HPP
#define CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_EVAL_HPP

#include "CylinderBank/vulkan/RequestedExtensions.hpp"
#include "CylinderBank/vulkan/devices/physical_device_features.hpp"

#include <vulkan/vulkan_raii.hpp>
#include <cstdint>
#include <expected>
#include <string>
#include <vector>

namespace cb::vulkan
{

struct PhysicalDeviceCapabilities final
{
    std::string name;

    std::uint32_t api_version { 0U };
    vk::PhysicalDeviceType type { vk::PhysicalDeviceType::eOther };

    PhysicalDeviceFeatureConfig features { };

    std::vector<vk::QueueFamilyProperties> queue_families { };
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

    PhysicalDeviceFeatureConfig features { };
    std::vector<std::string> extensions { };
};

enum class PhysicalDeviceRejection : std::uint8_t
{
    UnsupportedApiVersion,
    MissingGraphicsQueue,
    MissingRequiredFeature,
    MissingRequiredExtension
};

[[nodiscard]]
std::expected<PhysicalDevicePlan, PhysicalDeviceRejection>
evaluate_physical_device(PhysicalDeviceCapabilities const &capabilities,
                         PhysicalDeviceRequests const &requests,
                         std::uint32_t instance_api_version);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_EVAL_HPP