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

[[nodiscard]]
std::expected<bool, ValidationError>
negotiate_validation(ValidationMode mode, ValidationCapabilities capabilities);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_VALIDATION_HPP