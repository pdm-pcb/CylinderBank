#ifndef CYLINDERBANK_VULKAN_VALIDATION_HPP
#define CYLINDERBANK_VULKAN_VALIDATION_HPP

#include <cstdint>
#include <expected>

namespace cb::vulkan
{

enum class ValidationMode : std::uint8_t
{
    Disabled,
    Preferred,
    Required,
};

enum class ValidationError : std::uint8_t
{
    MissingValidationLayer,
    MissingDebugUtils,
};

struct ValidationCapabilities final
{
    bool validation_layer { false };
    bool debug_utils { false };
};

[[nodiscard]] constexpr
std::expected<bool, ValidationError>
negotiate_validation(ValidationMode const mode, ValidationCapabilities const capabilities) noexcept
{
    if (mode == ValidationMode::Disabled)
    {
        return false;
    }

    if (mode == ValidationMode::Required)
    {
        if (!capabilities.validation_layer)
        {
            return std::unexpected(ValidationError::MissingValidationLayer);
        }

        if (!capabilities.debug_utils)
        {
            return std::unexpected(ValidationError::MissingDebugUtils);
        }
    }

    return capabilities.validation_layer && capabilities.debug_utils;
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_VALIDATION_HPP