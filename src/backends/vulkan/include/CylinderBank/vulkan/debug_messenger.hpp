#ifndef CYLINDERBANK_VULKAN_INCLUDE_DEBUG_MESSAGES_HPP
#define CYLINDERBANK_VULKAN_INCLUDE_DEBUG_MESSAGES_HPP

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

class DiagCollector;

[[nodiscard]]
vk::DebugUtilsMessengerCreateInfoEXT
make_debug_messenger_info(DiagCollector &collector) noexcept;

VKAPI_ATTR vk::Bool32 VKAPI_CALL debug_messenger_callback(
    vk::DebugUtilsMessageSeverityFlagBitsEXT severity,
    vk::DebugUtilsMessageTypeFlagsEXT types,
    vk::DebugUtilsMessengerCallbackDataEXT const* data,
    void* user_data) noexcept;

} // cb::vulkan

#endif // CYLINDERBANK_VULKAN_INCLUDE_DEBUG_MESSAGES_HPP