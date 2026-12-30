#include "CylinderBank/vulkan/commands/submit_and_wait.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"

#include <vulkan/vulkan_raii.hpp>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <exception>

namespace cb::vulkan
{

// submit_and_wait() must never return or propagate an exception while its
// submitted work may still be executing, except when device loss permits
// resource destruction

[[nodiscard]]
vk::Result submit_and_wait(LogicalDevice const &logical_device,
                           vk::raii::CommandBuffer const &cmd_buffer)
{
    auto const &device = logical_device.native();
    auto const &queue = logical_device.graphics_queue();

    vk::CommandBufferSubmitInfo const cmd_submit_info {
        .commandBuffer = *cmd_buffer,
        .deviceMask = 1U,
    };

    vk::SubmitInfo2 const submit_info {
        .commandBufferInfoCount = 1U,
        .pCommandBufferInfos = &cmd_submit_info,
    };

    vk::raii::Fence const fence {
        device,
        vk::FenceCreateInfo { },
    };

    using namespace std::chrono_literals;
    auto constexpr timeout = static_cast<std::uint64_t>(std::chrono::nanoseconds { 5s }.count());

    auto const drain_or_terminate = [&queue]()
    {
        try
        {
            queue.waitIdle();
        }
        catch(vk::DeviceLostError const &)
        {
            throw;
        }
        catch(...)
        {
            std::fputs("Failed to establish GPU submission completion.\n", stderr);
            std::terminate();
        }
    };

    queue.submit2(submit_info, *fence);

    vk::Result result { };

    try
    {
        result = device.waitForFences(*fence, vk::True, timeout);
    }
    catch(vk::DeviceLostError const &)
    {
        throw;
    }
    catch(...)
    {
        drain_or_terminate();
        throw;
    }

    if(result != vk::Result::eSuccess)
    {
        drain_or_terminate();
    }

    return result;
}

} // namespace cb::vulkan