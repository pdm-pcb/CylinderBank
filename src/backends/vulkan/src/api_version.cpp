#include <CylinderBank/vulkan/api_version.hpp>
#include <vulkan/vulkan.hpp>

#include <algorithm>

namespace cb::vulkan
{

std::expected<std::uint32_t, ApiVersionError> negotiate_api_version(std::uint32_t const chosen_version)
{
    if (chosen_version < vk::ApiVersion13)
    {
        return std::unexpected(ApiVersionError::UnsupportedVersion);
    }

    if (VK_API_VERSION_VARIANT(chosen_version) != 0U)
    {
        return std::unexpected(ApiVersionError::UnsupportedVariant);
    }

    auto const trimmed_version = vk::makeApiVersion(
        VK_API_VERSION_VARIANT(0),
        VK_API_VERSION_MAJOR(chosen_version),
        VK_API_VERSION_MINOR(chosen_version),
        VK_API_VERSION_PATCH(0)
    );

    return std::min(trimmed_version, vk::ApiVersion14);
}

} // namespace cb::vulkan