#include "CylinderBank/vulkan/memory/MemoryAllocator.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "CylinderBank/vulkan/Instance.hpp"

#include <stdexcept>
#include <vk_mem_alloc.h>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

// =============================================================================
MemoryAllocator::MemoryAllocator(LogicalDevice const &device)
{
    auto const &physical_device = device.physical_device();
    auto const &instance = physical_device.instance();

    ::VmaVulkanFunctions functions { };
    functions.vkGetInstanceProcAddr = &::vkGetInstanceProcAddr;
    functions.vkGetDeviceProcAddr   = &::vkGetDeviceProcAddr;

    ::VmaAllocatorCreateInfo create_info { };
    create_info.instance         = static_cast<::VkInstance>(*instance.native());
    create_info.physicalDevice   = static_cast<::VkPhysicalDevice>(*physical_device.native());
    create_info.device           = static_cast<::VkDevice>(*device.native());
    create_info.vulkanApiVersion = device.api_version();
    create_info.pVulkanFunctions = &functions;

    auto const result = ::vmaCreateAllocator(
        &create_info,
        &_native
    );

    if (result != VK_SUCCESS)
    {
        throw std::runtime_error {
            "Failed to create Vulkan Memory Allocator: "
            + vk::to_string(static_cast<vk::Result>(result))
        };
    }
}

// =============================================================================
MemoryAllocator::~MemoryAllocator() noexcept
{
    if (_native != nullptr)
    {
        ::vmaDestroyAllocator(_native);
    }
}

} // namespace cb::vulkan