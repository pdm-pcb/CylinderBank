#include "CylinderBank/vulkan/Instance.hpp"

#include "CylinderBank/vulkan/api_version.hpp"
#include "CylinderBank/vulkan/instance_extensions.hpp"

namespace cb::vulkan
{

// =============================================================================
Instance::Instance(Config const &config)
{
    _negotiate_api_version(config.api_version);
    std::vector<char const *> extension_names;
    _negotiate_extensions(config.extensions, extension_names);

    vk::ApplicationInfo const app_info {
        .pNext = nullptr,
        .pApplicationName = config.app_name.data(),
        .applicationVersion = config.app_version,
        .pEngineName = "CylinderBank",
        .engineVersion = vk::makeVersion(0, 1, 0),
        .apiVersion = _api_version,
    };

    vk::InstanceCreateInfo const instance_create_info {
        .pNext = nullptr,
        .pApplicationInfo = &app_info,
        .enabledLayerCount = 0U,
        .ppEnabledLayerNames = nullptr,
        .enabledExtensionCount = static_cast<uint32_t>(extension_names.size()),
        .ppEnabledExtensionNames = extension_names.data(),
    };

    _instance = vk::raii::Instance(_context, instance_create_info);
}

// =============================================================================
Instance::Instance() : Instance::Instance(Config { })
{ }

// =============================================================================
void Instance::_negotiate_api_version(std::uint32_t const requested_version)
{
    // First, establish what API versions we're working with. Vulkan 1.0
    // doesn't expose the enumerate function, hence this mess of a ternary if
    auto const available_version =
        static_cast<bool>(_context.getDispatcher()->vkEnumerateInstanceVersion)
        ? _context.enumerateInstanceVersion()
        : vk::ApiVersion10;

    // Whoever wants a higher version, they can try for it
    auto const version = std::max(available_version, requested_version);

    auto const negotiated_version = negotiate_api_version(version);

    if (!negotiated_version)
    {
        throw std::runtime_error {
            "Could not negotiate Vulkan API version. "
            "CylinderBank requires 1.3 or newer"
        };
    }

    _api_version = *negotiated_version;
}

// =============================================================================
void Instance::_negotiate_extensions(InstanceExtensions const &requested_extensions,
                                     std::vector<char const *> &extension_names)
{
    auto const props = _context.enumerateInstanceExtensionProperties();
    std::vector<std::string> available_extensions;

    for (auto const &prop : props)
    {
        available_extensions.emplace_back(prop.extensionName.data());
    }

    auto const extensions = negotiate_instance_extensions(
        available_extensions,
        requested_extensions
    );

    if (!extensions)
    {
        throw std::runtime_error {
            "Required instance extensions not available: "
            + extensions.error().missing_extension
        };
    }

    _enabled_extensions = *extensions;

    extension_names.clear();
    extension_names.reserve(_enabled_extensions.size());
    for (auto const &name : _enabled_extensions)
    {
        extension_names.emplace_back(name.data());
    }
}

} // namespace cb::vulkan