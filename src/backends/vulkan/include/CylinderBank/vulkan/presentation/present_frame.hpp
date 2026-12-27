#ifndef CYLINDERBANK_VULKAN_PRESENTATION_PRESENT_FRAME_HPP
#define CYLINDERBANK_VULKAN_PRESENTATION_PRESENT_FRAME_HPP

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/presentation/PresentationFrame.hpp"
#include "CylinderBank/vulkan/presentation/Swapchain.hpp"

#include <chrono>
#include <cstdint>
#include <concepts>
#include <utility>
#include <stdexcept>

namespace cb::vulkan
{

class LogicalDevice;
class Swapchain;
struct PresentationFrame;

enum class FrameResult : std::uint8_t
{
    Presented,
    PresentedSuboptimal,
    OutOfDate,
    SurfaceLost,
    TryAgain,
};

template <typename Recorder>
concept FrameRecorder = requires(Recorder &&recorder_fn,
                                 vk::CommandBuffer const &cmd,
                                 vk::ImageView const &view,
                                 vk::Extent2D const &extent)
{
    { std::forward<Recorder>(recorder_fn)(cmd, view, extent) } -> std::same_as<void>;
};

template <FrameRecorder Recorder>
[[nodiscard]] FrameResult present_frame(LogicalDevice const &logical_device,
                                        Swapchain const &swapchain,
                                        PresentationFrame &frame,
                                        Recorder &&record_fn)
{
    recycle_frame(logical_device, frame);

    try
    {
        using namespace std::chrono_literals;
        auto constexpr acquire_timeout =
            static_cast<uint64_t>(std::chrono::nanoseconds{ 100ms }.count());

        auto const [acquire_result, image_index] =
            swapchain.native().acquireNextImage(acquire_timeout,
                                                *frame.image_available,
                                                vk::Fence { });

        if(acquire_result == vk::Result::eTimeout || acquire_result == vk::Result::eNotReady)
        {
            return FrameResult::TryAgain;
        }

        // Record commands
        auto const &cmd = frame.buffers.front();
        cmd.begin(vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        });

        auto const &target = swapchain.image(image_index);

        begin_recording_presentable_image(*cmd, target.image);
        std::forward<Recorder>(record_fn)(*cmd, *target.view, swapchain.config().extent);
        end_recording_presentable_image(*cmd, target.image);

        cmd.end();

        // Submit commands
        vk::SemaphoreSubmitInfo const image_available_info {
            .semaphore = *frame.image_available,
            .stageMask = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        };

        vk::SemaphoreSubmitInfo const render_finished_info {
            .semaphore = *target.render_finished,
            .stageMask = vk::PipelineStageFlagBits2::eAllCommands,
        };

        vk::CommandBufferSubmitInfo const cmd_submit_info {
            .commandBuffer = *cmd,
            .deviceMask = 1U,
        };

        vk::SubmitInfo2 const submit_info {
            .waitSemaphoreInfoCount = 1U,
            .pWaitSemaphoreInfos = &image_available_info,

            .commandBufferInfoCount = 1U,
            .pCommandBufferInfos = &cmd_submit_info,

            .signalSemaphoreInfoCount = 1U,
            .pSignalSemaphoreInfos = &render_finished_info,
        };

        logical_device.native().resetFences(*frame.submission_complete);

        logical_device.graphics_queue().submit2(submit_info, *frame.submission_complete);

        // Present image
        auto const swapchain_handle = *swapchain.native();
        auto const render_finished = *target.render_finished;

        vk::PresentInfoKHR const present_info {
            .waitSemaphoreCount = 1U,
            .pWaitSemaphores = &render_finished,

            .swapchainCount = 1U,
            .pSwapchains = &swapchain_handle,
            .pImageIndices = &image_index,
        };

        auto const present_result = logical_device.present_queue()->presentKHR(present_info);

        if(acquire_result == vk::Result::eSuboptimalKHR
           || present_result == vk::Result::eSuboptimalKHR)
        {
            return FrameResult::PresentedSuboptimal;
        }

        return FrameResult::Presented;
    }
    catch(vk::OutOfDateKHRError const &)
    {
        return FrameResult::OutOfDate;
    }
    catch(vk::SurfaceLostKHRError const &)
    {
        return FrameResult::SurfaceLost;
    }
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_PRESENTATION_PRESENT_FRAME_HPP