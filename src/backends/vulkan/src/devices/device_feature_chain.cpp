#include "CylinderBank/vulkan/devices/device_feature_chain.hpp"

#include "CylinderBank/vulkan/devices/physical_device_features.hpp"

#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

[[nodiscard]]
DeviceFeatureChain make_device_feature_chain(PhysicalDeviceFeatureConfig const &features) noexcept
{
    DeviceFeatureChain chain;

    auto &features10 = chain.get<vk::PhysicalDeviceFeatures2>().features;
    features10.fillModeNonSolid  = features.fill_mode_nonsolid;
    features10.samplerAnisotropy = features.sampler_anisotropy;

    auto &features13 = chain.get<vk::PhysicalDeviceVulkan13Features>();
    features13.synchronization2 = features.sync2;
    features13.dynamicRendering = features.dynamic_rendering;

    return chain;
}

} // namespace cb::vulkan