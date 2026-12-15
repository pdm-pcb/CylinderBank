#include "CylinderBank/vulkan/RequestedExtensions.hpp"

#include <algorithm>
#include <expected>
#include <span>
#include <string>
#include <vector>

namespace cb::vulkan
{

std::expected<std::vector<std::string>, ExtensionError>
negotiate_extensions(std::span<std::string const> available_extensions,
                     RequestedExtensions const& requested_extensions)
{
    std::vector<std::string> enabled;

    for (auto const &required_extension : requested_extensions.required)
    {
        if (!std::ranges::contains(available_extensions, required_extension))
        {
            return std::unexpected(
                ExtensionError { .missing_extension = required_extension }
            );
        }

        if (!std::ranges::contains(enabled, required_extension))
        {
            enabled.emplace_back(required_extension);
        }
    }

    for (auto const &optional_extension : requested_extensions.optional)
    {
        if (std::ranges::contains(available_extensions, optional_extension)
            && !std::ranges::contains(enabled, optional_extension))
        {
            enabled.emplace_back(optional_extension);
        }
    }

    return enabled;
}

} // namespace cb::vulkan