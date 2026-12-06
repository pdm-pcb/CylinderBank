#ifndef CYLINDERBANK_VULKAN_API_VERSION_HPP
#define CYLINDERBANK_VULKAN_API_VERSION_HPP

#include <cstdint>
#include <expected>

namespace cb::vulkan
{

enum class ApiVersionError : std::uint8_t
{
    UnsupportedVersion,
    UnsupportedVariant,
};

[[nodiscard]]
std::expected<std::uint32_t, ApiVersionError>
negotiate_api_version(std::uint32_t chosen_version);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_API_VERSION_HPP