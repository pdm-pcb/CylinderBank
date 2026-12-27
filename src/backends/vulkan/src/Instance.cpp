#include "CylinderBank/vulkan/Instance.hpp"

#include "CylinderBank/vulkan/RequestedExtensions.hpp"
#include "CylinderBank/vulkan/api_version.hpp"
#include "CylinderBank/vulkan/debug_messenger.hpp"
#include "CylinderBank/vulkan/DiagCollector.hpp"
#include "CylinderBank/vulkan/validation.hpp"
#include "CylinderBank/version.hpp"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

// =============================================================================
Instance::Instance(Config const &config) :
    _diagnostics { config.diagnostics
                       ? config.diagnostics
                       : std::make_shared<DiagCollector>()}
{
    _negotiate_api_version(config.api_version);

    // Gather the available instance extensions
    auto const extension_props =
        _context.enumerateInstanceExtensionProperties();
    std::vector<std::string> instance_extensions;
    instance_extensions.reserve(extension_props.size());
    for (auto const &prop : extension_props)
    {
        instance_extensions.emplace_back(prop.extensionName.data());
    }


    // Checking for validation as a layer
    auto const available_layers = _context.enumerateInstanceLayerProperties();
    std::string const validation_layer_name { "VK_LAYER_KHRONOS_validation" };
    bool const validation_layer_available = std::ranges::any_of(
        available_layers,
        [&validation_layer_name](auto const &layer)
        {
            return validation_layer_name == layer.layerName.data();
        }
    );

    // Grab the validation related extensions. Some will already be captured in
    // the extension_props vector above, but some may not.
    std::vector<std::string> validation_extensions;
    if (config.validation != ValidationMode::Disabled && validation_layer_available)
    {
        for (auto const &prop :
            _context.enumerateInstanceExtensionProperties(validation_layer_name))
        {
            validation_extensions.emplace_back(prop.extensionName.data());
        }
    }

    // Come to a final conclusion about whether we've got debug utils
    bool const debug_utils_available =
        std::ranges::contains(instance_extensions, VK_EXT_DEBUG_UTILS_EXTENSION_NAME)
        || std::ranges::contains(validation_extensions, VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

    auto const validation_result = negotiate_validation(
        config.validation,
        {
            .validation_layer = validation_layer_available,
            .debug_utils = debug_utils_available
        }
    );

    if (!validation_result)
    {
        switch (validation_result.error())
        {
        case ValidationError::MissingValidationLayer:
            throw std::runtime_error { "Required validation layer not available." };
        case ValidationError::MissingDebugUtils:
            throw std::runtime_error { "Required debug utils not available." };
        default:
            throw std::runtime_error { "Unknown validation negotiation failure." };
        }
    }

    _validation_enabled = *validation_result;

    // Here we're going to make a local copy of the requested extensions to make
    // sure a request for validation includes debug utils, the layer c_str, etc
    auto requirements = config.extensions;
    std::vector<char const *> layer_names;

    if (_validation_enabled)
    {
        instance_extensions.insert(instance_extensions.end(),
                                   validation_extensions.begin(),
                                   validation_extensions.end());

        layer_names.emplace_back(validation_layer_name.c_str());
        requirements.required.emplace_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    }

    if(config.synchronization_validation)
    {
        if(!_validation_enabled)
        {
            throw std::runtime_error("Sync validation requires base validation.");
        }

        requirements.required.emplace_back(VK_EXT_LAYER_SETTINGS_EXTENSION_NAME);
    }

    auto const extensions = negotiate_extensions(
        instance_extensions,
        requirements
    );

    if (!extensions)
    {
        throw std::runtime_error {
            "Required instance extensions not available: "
            + extensions.error().missing_extension
        };
    }

    _enabled_extensions = *extensions;

    vk::ApplicationInfo const app_info {
        .pNext = nullptr,
        .pApplicationName = config.app_name.data(),
        .applicationVersion = config.app_version,
        .pEngineName = "CylinderBank",
        .engineVersion = vk::makeApiVersion(
            0U,
            cb::version_major,
            cb::version_minor,
            cb::version_patch
        ),
        .apiVersion = _api_version,
    };

    std::vector<char const *> extension_names;
    extension_names.reserve(_enabled_extensions.size());
    for (auto const &name : _enabled_extensions)
    {
        extension_names.emplace_back(name.data());
    }

    auto const messenger_info = make_debug_messenger_info(*_diagnostics);

    vk::Bool32 const enable_sync_layer = vk::True;

    vk::LayerSettingEXT const sync_layer_settings
    {
        .pLayerName = "VK_LAYER_KHRONOS_validation",
        .pSettingName = "validate_sync",
        .type = vk::LayerSettingTypeEXT::eBool32,
        .valueCount = 1U,
        .pValues = &enable_sync_layer,
    };

    vk::LayerSettingsCreateInfoEXT const sync_layer_create_info
    {
        .pNext = &messenger_info,
        .settingCount = 1U,
        .pSettings = &sync_layer_settings
    };

    void const *instance_pnext = _validation_enabled
        ? &messenger_info
        : nullptr;

    if(config.synchronization_validation)
    {
        instance_pnext = &sync_layer_create_info;
    }

    vk::InstanceCreateInfo const instance_create_info {
        .pNext = instance_pnext,
        .pApplicationInfo = &app_info,
        .enabledLayerCount = static_cast<uint32_t>(layer_names.size()),
        .ppEnabledLayerNames = layer_names.data(),
        .enabledExtensionCount = static_cast<uint32_t>(extension_names.size()),
        .ppEnabledExtensionNames = extension_names.data(),
    };

    _instance = vk::raii::Instance(_context, instance_create_info);

    if (_validation_enabled)
    {
        _debug_messenger = _instance.createDebugUtilsMessengerEXT(messenger_info);
    }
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

    auto const negotiated_version =
        negotiate_api_version(requested_version, available_version);

    if (!negotiated_version)
    {
        throw std::runtime_error {
            "Could not negotiate Vulkan API version. "
            "CylinderBank requires 1.3 or newer"
        };
    }

    _api_version = *negotiated_version;
}

} // namespace cb::vulkan