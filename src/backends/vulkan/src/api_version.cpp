#include <CylinderBank/vulkan/api_version.hpp>
#include <vulkan/vulkan.hpp>

#include <algorithm>

namespace cb::vulkan
{

std::expected<std::uint32_t, ApiVersionError>
negotiate_api_version(std::uint32_t const chosen_version, std::uint32_t const available_version)
{
    if (vk::apiVersionVariant(chosen_version) != 0U
        || vk::apiVersionVariant(available_version) != 0U)
    {
        return std::unexpected(ApiVersionError::UnsupportedVariant);
    }

    if (chosen_version < vk::ApiVersion13 || available_version < vk::ApiVersion13)
    {
        return std::unexpected(ApiVersionError::UnsupportedVersion);
    }

    if (chosen_version == available_version)
    {
        return chosen_version;
    }

    auto const trimmed_chosen = vk::makeApiVersion(
            vk::apiVersionVariant(0U),
            vk::apiVersionMajor(chosen_version),
            vk::apiVersionMinor(chosen_version),
            vk::apiVersionPatch(0U)
            );

    auto const trimmed_available = vk::makeApiVersion(
            vk::apiVersionVariant(0U),
            vk::apiVersionMajor(available_version),
            vk::apiVersionMinor(available_version),
            vk::apiVersionPatch(0U)
    );

    return std::min(trimmed_chosen, trimmed_available);
}

} // namespace cb::vulkan