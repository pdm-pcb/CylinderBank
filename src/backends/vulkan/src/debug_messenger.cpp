#include "CylinderBank/vulkan/debug_messenger.hpp"
#include "CylinderBank/vulkan/DiagCollector.hpp"

#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

// =============================================================================
vk::DebugUtilsMessengerCreateInfoEXT
make_debug_messenger_info(DiagCollector &collector) noexcept
{
    return {
        .messageSeverity =
            // vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo
            vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning
            | vk::DebugUtilsMessageSeverityFlagBitsEXT::eError,

        .messageType =
            vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral
            | vk::DebugUtilsMessageTypeFlagBitsEXT::eValidation
            | vk::DebugUtilsMessageTypeFlagBitsEXT::ePerformance,

        .pfnUserCallback = &debug_messenger_callback,

        .pUserData = &collector
    };
}

// =============================================================================
VKAPI_ATTR vk::Bool32 VKAPI_CALL debug_messenger_callback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT severity,
    vk::DebugUtilsMessageTypeFlagsEXT types,
    vk::DebugUtilsMessengerCallbackDataEXT const *callback_data,
    void *user_data) noexcept
{
    auto * const collector = static_cast<DiagCollector *>(user_data);

    if (collector == nullptr)
    {
        return vk::False;
    }

    if (callback_data == nullptr)
    {
        collector->note_dropped_message();
        return vk::False;
    }

    try
    {
        collector->record({
            .severity = severity,
            .types = types,
            .id = callback_data->pMessageIdName
                ? callback_data->pMessageIdName
                : "",
            .text = callback_data->pMessage
                    ? callback_data->pMessage
                    : ""
        });
    }
    catch (...)
    {
        collector->note_dropped_message();
    }

    return vk::False;
}

} // cb::vulkan