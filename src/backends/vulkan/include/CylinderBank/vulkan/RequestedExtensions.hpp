#ifndef CYLINDERBANK_VULKAN_EXTENSIONS_H
#define CYLINDERBANK_VULKAN_EXTENSIONS_H

#include <expected>
#include <span>
#include <string>
#include <vector>

namespace cb::vulkan
{

struct RequestedExtensions
{
    std::vector<std::string> required;
    std::vector<std::string> optional;
};

struct ExtensionError
{
    std::string missing_extension;
};

[[nodiscard]]
std::expected<std::vector<std::string>, ExtensionError>
negotiate_extensions(std::span<std::string const> available_extensions,
                     RequestedExtensions const &requested_extensions);

} // namespace cb::vulkan

#endif //CYLINDERBANK_VULKAN_EXTENSIONS_H
