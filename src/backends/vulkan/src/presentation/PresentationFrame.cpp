#include "CylinderBank/vulkan/presentation/PresentationFrame.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"

namespace cb::vulkan
{

// ===============================================================================================
PresentationFrame::PresentationFrame(LogicalDevice const &device)
    : pool { device, device.graphics_queue_family_index() },
      buffers { pool.allocate_primary_buffers() },
      image_available { device.native(), vk::SemaphoreCreateInfo { } },
      submission_complete {
          device.native(),
          vk::FenceCreateInfo { .flags = vk::FenceCreateFlagBits::eSignaled },
      }
{
}

// ===============================================================================================
void begin_recording_presentable_image(vk::CommandBuffer const cmd, vk::Image const image)
{
    vk::ImageSubresourceRange constexpr range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    auto const barrier =
        make_image_barrier(image,
                           range,
                           {
                               .layout = vk::ImageLayout::eUndefined,
                               .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                               .access = { },
                           },
                           {
                               .layout = vk::ImageLayout::eColorAttachmentOptimal,
                               .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                               .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                           });

    record_image_barrier(cmd, barrier);
}

// ===============================================================================================
void end_recording_presentable_image(vk::CommandBuffer const cmd, vk::Image const image)
{
    vk::ImageSubresourceRange constexpr range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    auto const barrier =
        make_image_barrier(image,
                           range,
                           {
                               .layout = vk::ImageLayout::eColorAttachmentOptimal,
                               .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                               .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                           },
                           {
                               .layout = vk::ImageLayout::ePresentSrcKHR,
                               .stages = { },
                               .access = { },
                           });

    record_image_barrier(cmd, barrier);
}

} // namespace cb::vulkan