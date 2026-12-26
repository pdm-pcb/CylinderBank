#ifndef CYLINDERBANK_VULKAN_PRESENTATION_PRESENTATION_FRAME_HPP
#define CYLINDERBANK_VULKAN_PRESENTATION_PRESENTATION_FRAME_HPP

#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "CylinderBank/vulkan/commands/DeferredResources.hpp"
#include "vulkan/vulkan_raii.hpp"

namespace cb::vulkan
{

class LogicalDevice;

struct PresentationFrame final
{
    explicit PresentationFrame(LogicalDevice const &device);

    explicit PresentationFrame(LogicalDevice const &&) = delete;

    PresentationFrame(PresentationFrame const &) = delete;
    PresentationFrame(PresentationFrame &&) = delete;

    PresentationFrame & operator=(PresentationFrame const &) = delete;
    PresentationFrame & operator=(PresentationFrame &&) = delete;

    CommandPool pool;
    vk::raii::CommandBuffers buffers;
    vk::raii::Semaphore image_available;
    vk::raii::Fence submission_complete;

    DeferredResources retired_resources;
};

void begin_recording_presentable_image(vk::CommandBuffer cmd, vk::Image image);
void end_recording_presentable_image(vk::CommandBuffer cmd, vk::Image image);

void recycle_frame(LogicalDevice const &logical_device, PresentationFrame &frame);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_PRESENTATION_PRESENTATION_FRAME_HPP