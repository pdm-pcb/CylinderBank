#include "CylinderBank/vulkan/validation.hpp"

namespace cb::vulkan
{

std::expected<bool, ValidationError>
negotiate_validation(ValidationMode const mode, ValidationCapabilities const capabilities)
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