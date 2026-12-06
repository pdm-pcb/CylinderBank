#include "CylinderBank/vulkan/Instance.hpp"

#include "CylinderBank/vulkan/api_version.hpp"

namespace cb::vulkan
{

Instance::Instance()
{
    // First, establish what API versions we're working with. Vulkan 1.0
    // doesn't expose the enumerate function, hence this mess of a ternary if
    auto const available_version =
        static_cast<bool>(_context.getDispatcher()->vkEnumerateInstanceVersion)
        ? _context.enumerateInstanceVersion()
        : vk::ApiVersion10;

    auto const negotiated_version = negotiate_api_version(available_version);

    if (!negotiated_version)
    {
        throw std::runtime_error {
            "CylinderBank requires Vulkan 1.3 or newer"
        };
    }

    _api_version = *negotiated_version;

    vk::ApplicationInfo constexpr app_info {
        .pNext = nullptr,
        .pApplicationName = "CBSandbox",
        .applicationVersion = vk::makeVersion(0, 1, 0),
        .pEngineName = "CylinderBank",
        .engineVersion = vk::makeVersion(0, 1, 0),
        .apiVersion = vk::ApiVersion14,
    };

    vk::InstanceCreateInfo const instance_create_info {
        .pNext = nullptr,
        .pApplicationInfo = &app_info,
        .enabledLayerCount = 0U,
        .ppEnabledLayerNames = nullptr,
        .enabledExtensionCount = 0U,
        .ppEnabledExtensionNames = nullptr,
    };

    _instance = vk::raii::Instance(_context, instance_create_info);
}

} // namespace cb::vulkan