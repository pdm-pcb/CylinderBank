#ifndef CYLINDERBANK_VULKAN_COMMANDS_SUBMITANDWAIT_HPP
#define CYLINDERBANK_VULKAN_COMMANDS_SUBMITANDWAIT_HPP

#include <vulkan/vulkan.hpp>

namespace vk::raii
{
class CommandBuffer;
}

namespace cb::vulkan
{

class LogicalDevice;

// Submits a command buffer to the graphics queue and waits for completion.
//
// Returns eSuccess on completion, or eTimeout if the initial
// wait timed out but the queue has subsequently been drained.
//
// Propagates Vulkan errors only after resource destruction is safe,
// including device loss.
//
// Terminates if submission completion cannot be established.
//
// Caller must externally synchronize host access to the graphics queue.
vk::Result submit_and_wait(LogicalDevice const &logical_device,
                           vk::raii::CommandBuffer const &cmd_buffer);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_COMMANDS_SUBMITANDWAIT_HPP