#ifndef CYLINDERBANK_SUBMIT_AND_WAIT_HPP
#define CYLINDERBANK_SUBMIT_AND_WAIT_HPP

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{
[[nodiscard]] inline
vk::Result submit_and_wait(LogicalDevice const &logical_device,
                           vk::raii::CommandBuffer const &cmd_buffer)
{
    vk::CommandBufferSubmitInfo cmd_submit_info {
        .commandBuffer = *cmd_buffer,
        .deviceMask = 1U,
    };

    vk::SubmitInfo2 const submit_info {
        .commandBufferInfoCount = 1U,
        .pCommandBufferInfos = &cmd_submit_info,
    };

    auto const &device = logical_device.native();
    auto const &queue = logical_device.graphics_queue();

    vk::raii::Fence const fence {
        device,
        vk::FenceCreateInfo { },
    };

    queue.submit2(submit_info, *fence);

    using namespace std::chrono_literals;
    auto constexpr timeout = static_cast<uint64_t>(std::chrono::nanoseconds{ 5s }.count());

    auto const result = device.waitForFences(*fence,
                                             vk::True,
                                             timeout);

    if (result == vk::Result::eTimeout)
    {
        queue.waitIdle();
    }

    return result;
}

[[nodiscard]] inline
vk::Result one_time_submit_and_wait(LogicalDevice const &logical_device,
                                    vk::raii::CommandBuffers const &cmd_buffers)
{
    std::vector<vk::CommandBufferSubmitInfo> cmd_submit_infos(cmd_buffers.size());

    auto const &device = logical_device.native();
    auto const &queue = logical_device.graphics_queue();

    for (std::size_t i = 0U; i < cmd_buffers.size(); ++i)
    {
        cmd_buffers[i].begin(
            vk::CommandBufferBeginInfo {
                .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
            }
        );

        cmd_buffers[i].end();

        cmd_submit_infos[i].commandBuffer = *cmd_buffers[i];
        cmd_submit_infos[i].deviceMask = 1U;
    }

    vk::SubmitInfo2 const submit_info {
        .commandBufferInfoCount = static_cast<std::uint32_t>(cmd_submit_infos.size()),
        .pCommandBufferInfos = cmd_submit_infos.data(),
    };

    vk::raii::Fence const fence {
        device,
        vk::FenceCreateInfo { }
    };

    queue.submit2(submit_info, *fence);

    using namespace std::chrono_literals;
    auto constexpr timeout = static_cast<uint64_t>(std::chrono::nanoseconds{ 5s }.count());

    auto const result = device.waitForFences(*fence,
                                             vk::True,
                                             timeout);

    if (result == vk::Result::eTimeout)
    {
        queue.waitIdle();
    }

    return result;
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_SUBMIT_AND_WAIT_HPP