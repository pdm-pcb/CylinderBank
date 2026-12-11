#ifndef CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_EVAL_HPP
#define CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_EVAL_HPP

#include <vulkan/vulkan_raii.hpp>

#include "CylinderBank/vulkan/devices/physical_device_features.hpp"
#include "CylinderBank/vulkan/extensions.hpp"

namespace cb::vulkan
{

struct PhysicalDeviceCapabilities final
{
    std::string name;

    std::uint32_t api_version {};
    vk::PhysicalDeviceType type { vk::PhysicalDeviceType::eOther };

    PhysicalDeviceFeatureConfig features;

    std::vector<vk::QueueFamilyProperties> queue_families;
    std::vector<std::string> extensions;
};

struct PhysicalDeviceRequirements final
{
    PhysicalDeviceRequestedFeatures features;
    Extensions extensions;
};

struct PhysicalDevicePlan final
{
    std::uint32_t api_version {};
    std::uint32_t graphics_queue_family_index {};

    PhysicalDeviceFeatureConfig features;
    std::vector<std::string> extensions;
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
                         PhysicalDeviceRequirements const &requirements,
                         std::uint32_t instance_api_version);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_EVAL_HPP