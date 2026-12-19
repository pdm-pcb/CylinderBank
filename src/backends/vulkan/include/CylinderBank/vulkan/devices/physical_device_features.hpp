#ifndef CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_FEATURES_HPP
#define CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_FEATURES_HPP

#include <vulkan/vulkan_raii.hpp>
#include <expected>
#include <cstdint>

namespace cb::vulkan
{

enum class PhysicalDeviceFeatureError : uint8_t
{
    FillModeNonSolid,
    SamplerAnisotropy,
    Sync2,
    DynamicRendering,
};

struct PhysicalDeviceFeatureConfig final
{
    bool fill_mode_nonsolid { false };
    bool sampler_anisotropy { false };
    bool sync2              { false };
    bool dynamic_rendering  { false };

    bool operator==(PhysicalDeviceFeatureConfig const& other) const = default;
};

struct PhysicalDeviceConfigurableFeatures final
{
    bool fill_mode_nonsolid { false };
    bool sampler_anisotropy { false };
};

struct PhysicalDeviceRequestedFeatures final
{
    PhysicalDeviceConfigurableFeatures required;
    PhysicalDeviceConfigurableFeatures optional;
};

[[nodiscard]]
std::expected<PhysicalDeviceFeatureConfig, PhysicalDeviceFeatureError>
negotiate_physical_device_features(
    PhysicalDeviceFeatureConfig const &available,
    PhysicalDeviceRequestedFeatures const &requested
) noexcept;

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_FEATURES_HPP