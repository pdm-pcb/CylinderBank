#ifndef CYLINDERBANK_VULKAN_COMMANDS_RECORDANDWAIT_HPP
#define CYLINDERBANK_VULKAN_COMMANDS_RECORDANDWAIT_HPP

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "CylinderBank/vulkan/commands/submit_and_wait.hpp"

#include <vulkan/vulkan.hpp>

#include <concepts>
#include <stdexcept>
#include <utility>

namespace cb::vulkan
{

class LogicalDevice;

template<typename Recorder>
    requires std::invocable<Recorder, vk::CommandBuffer>
void record_and_wait(LogicalDevice const &logical_device, Recorder &&recorder)
{
    CommandPool pool {
        logical_device,
        logical_device.graphics_queue_family_index(),
    };

    auto const buffers = pool.allocate_primary_buffers();
    auto const &cmd_buffer = buffers.front();

    cmd_buffer.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );

    std::forward<Recorder>(recorder)(*cmd_buffer);

    cmd_buffer.end();

    auto const result = submit_and_wait(logical_device, cmd_buffer);

    if(result != vk::Result::eSuccess)
    {
        throw std::runtime_error {
            "Command submission failed: " + vk::to_string(result)
        };
    }
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_COMMANDS_RECORDANDWAIT_HPP