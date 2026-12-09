#ifndef CYLINDERBANK_VULKAN_INSTANCE_EXTENSIONS_H
#define CYLINDERBANK_VULKAN_INSTANCE_EXTENSIONS_H

#include <expected>
#include <span>
#include <string>
#include <vector>

namespace cb::vulkan
{

struct InstanceExtensions
{
    std::vector<std::string> required;
    std::vector<std::string> optional;
};

struct InstanceExtensionError
{
    std::string missing_extension;
};

[[nodiscard]]
std::expected<std::vector<std::string>, InstanceExtensionError>
negotiate_instance_extensions(std::span<std::string const> available_extensions,
                              InstanceExtensions const &requested_extensions);

} // namespace cb::vulkan

#endif //CYLINDERBANK_VULKAN_INSTANCE_EXTENSIONS_H
