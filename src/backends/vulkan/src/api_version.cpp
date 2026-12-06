#include <CylinderBank/vulkan/api_version.hpp>
#include <vulkan/vulkan.hpp>

#include <algorithm>

namespace cb::vulkan
{

std::expected<std::uint32_t, ApiVersionError> negotiate_api_version(std::uint32_t const chosen_version)
{
    if (vk::apiVersionVariant(chosen_version) != 0U)
    {
        return std::unexpected(ApiVersionError::UnsupportedVariant);
    }

    if (chosen_version < vk::ApiVersion13)
    {
        return std::unexpected(ApiVersionError::UnsupportedVersion);
    }

    auto const trimmed_version = vk::makeApiVersion(
        vk::apiVersionVariant(0U),
        vk::apiVersionMajor(chosen_version),
        vk::apiVersionMinor(chosen_version),
        vk::apiVersionPatch(0U)
    );

    return std::min(trimmed_version, vk::ApiVersion14);
}

} // namespace cb::vulkan