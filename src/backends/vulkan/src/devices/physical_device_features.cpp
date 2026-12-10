#include "CylinderBank/vulkan/devices/physical_device_features.hpp"

namespace cb::vulkan
{

[[nodiscard]]
std::expected<PhysicalDeviceFeatures, PhysicalDeviceFeature>
negotiate_physical_device_features(
    PhysicalDeviceFeatures const &available,
    PhysicalDeviceFeatureRequirements const &requirements
)
{
    if (requirements.required.sync2 && !available.sync2)
    {
        return std::unexpected { PhysicalDeviceFeature::Sync2 };
    }
    if (requirements.required.dynamic_rendering && !available.dynamic_rendering)
    {
        return std::unexpected { PhysicalDeviceFeature::DynamicRendering };
    }
    if (requirements.required.fill_mode_nonsolid && !available.fill_mode_nonsolid)
    {
        return std::unexpected { PhysicalDeviceFeature::FillModeNonSolid };
    }
    if (requirements.required.sampler_anisotropy && !available.sampler_anisotropy)
    {
        return std::unexpected { PhysicalDeviceFeature::SamplerAnisotropy };
    }

    auto selected = requirements.required;

    selected.fill_mode_nonsolid |=
        (requirements.optional.fill_mode_nonsolid && available.fill_mode_nonsolid);

    selected.sampler_anisotropy |=
        (requirements.optional.sampler_anisotropy && available.sampler_anisotropy);

    selected.sync2 |= (requirements.optional.sync2 && available.sync2);

    selected.dynamic_rendering |=
        (requirements.optional.dynamic_rendering && available.dynamic_rendering);

    return selected;
}

} // namespace cb::vulkan