#include "CylinderBank/vulkan/devices/physical_device_features.hpp"

#include <expected>

namespace cb::vulkan
{

[[nodiscard]]
std::expected<PhysicalDeviceFeatureConfig, PhysicalDeviceFeatureError>
negotiate_physical_device_features(
    PhysicalDeviceFeatureConfig const &available,
    PhysicalDeviceRequestedFeatures const &requested
) noexcept
{
    if (!available.sync2)
    {
        return std::unexpected { PhysicalDeviceFeatureError::Sync2 };
    }
    if (!available.dynamic_rendering)
    {
        return std::unexpected { PhysicalDeviceFeatureError::DynamicRendering };
    }

    PhysicalDeviceFeatureConfig selected {
        .sync2 = true,
        .dynamic_rendering = true,
    };

    if (requested.required.fill_mode_nonsolid)
    {
        if (!available.fill_mode_nonsolid)
        {
            return std::unexpected {
                PhysicalDeviceFeatureError::FillModeNonSolid
            };
        }

        selected.fill_mode_nonsolid = true;
    }

    if (requested.required.sampler_anisotropy)
    {
        if (!available.sampler_anisotropy)
        {
            return std::unexpected {
                PhysicalDeviceFeatureError::SamplerAnisotropy
            };
        }

        selected.sampler_anisotropy = true;
    }

    selected.fill_mode_nonsolid |=
        (requested.optional.fill_mode_nonsolid && available.fill_mode_nonsolid);

    selected.sampler_anisotropy |=
        (requested.optional.sampler_anisotropy && available.sampler_anisotropy);

    return selected;
}

} // namespace cb::vulkan