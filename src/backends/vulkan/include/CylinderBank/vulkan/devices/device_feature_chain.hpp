#ifndef CYLINDERBANK_VULKAN_DEVICES_DEVICE_FEATURE_CHAIN_HPP
#define CYLINDERBANK_VULKAN_DEVICES_DEVICE_FEATURE_CHAIN_HPP

#include "physical_device_features.hpp"

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

using DeviceFeatureChain =
    vk::StructureChain<vk::PhysicalDeviceFeatures2,
                       vk::PhysicalDeviceVulkan13Features>;

struct PhysicalDeviceFeatureConfig;

[[nodiscard]]
DeviceFeatureChain make_device_feature_chain(PhysicalDeviceFeatureConfig const &features) noexcept;

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_DEVICE_FEATURE_CHAIN_HPP