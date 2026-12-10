#ifndef CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_FEATURES_HPP
#define CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_FEATURES_HPP

#include <vulkan/vulkan_raii.hpp>

#include <expected>

namespace cb::vulkan
{

enum class PhysicalDeviceFeature : uint8_t
{
    FillModeNonSolid,
    SamplerAnisotropy,
    Sync2,
    DynamicRendering,
};

struct PhysicalDeviceFeatures final
{
    bool fill_mode_nonsolid { false };
    bool sampler_anisotropy { false };
    bool sync2              { false };
    bool dynamic_rendering  { false };

    bool operator==(PhysicalDeviceFeatures const& other) const = default;
};

struct PhysicalDeviceFeatureRequirements final
{
    PhysicalDeviceFeatures required;
    PhysicalDeviceFeatures optional;
};

[[nodiscard]]
std::expected<PhysicalDeviceFeatures, PhysicalDeviceFeature>
negotiate_physical_device_features(
    PhysicalDeviceFeatures const &available,
    PhysicalDeviceFeatureRequirements const &requirements
);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_FEATURES_HPP