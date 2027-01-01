#ifndef CB_TEST_OFFSCREENCOLORTARGET_HPP
#define CB_TEST_OFFSCREENCOLORTARGET_HPP

#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/ImageView.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"
#include "rendering/image_readback.hpp"
#include "rendering/pixels.hpp"

#include <cstddef>
#include <span>
#include <vector>

#include <vulkan/vulkan.hpp>

namespace cb::vulkan::test
{

struct OffscreenColorTarget final
{
    OffscreenColorTarget(LogicalDevice const &device,
                         MemoryAllocator const &allocator,
                         vk::Extent2D const extent,
                         vk::ImageUsageFlags const additional_usage = { })
        : image {
              allocator,
              {
                  .extent = extent,
                  .format = format,
                  .usage = vk::ImageUsageFlagBits::eColorAttachment
                         | vk::ImageUsageFlagBits::eTransferSrc
                         | additional_usage,
              },
          },
          view {
              device,
              image,
              full_subresource_range(image.description(), vk::ImageAspectFlagBits::eColor),
          },
          readback {
              allocator,
              {
                  .size = static_cast<vk::DeviceSize>(extent.width)
                          * extent.height * sizeof(Rgba8),
                  .usage = vk::BufferUsageFlagBits::eTransferDst,
                  .access = MemoryAccess::Readback,
              },
          }
    {
    }

    static constexpr auto format = vk::Format::eR8G8B8A8Unorm;

    OffscreenColorTarget(LogicalDevice const &&,
                         MemoryAllocator const &,
                         vk::Extent2D,
                         vk::ImageUsageFlags = { }) = delete;
    OffscreenColorTarget(LogicalDevice const &,
                         MemoryAllocator const &&,
                         vk::Extent2D,
                         vk::ImageUsageFlags = { }) = delete;

    OffscreenColorTarget(OffscreenColorTarget const &) = delete;
    OffscreenColorTarget(OffscreenColorTarget &&) = delete;
    OffscreenColorTarget &operator=(OffscreenColorTarget const &) = delete;
    OffscreenColorTarget &operator=(OffscreenColorTarget &&) = delete;

    // Discards the old contents. The caller must have completed any previous
    // GPU uses; this does not synchronize reuse within a submission.
    void prepare_color(vk::CommandBuffer const cmd) const
    {
        auto const color_range =
            full_subresource_range(image.description(), vk::ImageAspectFlagBits::eColor);

        auto const pre_render =
            make_image_barrier(image.handle(),
                               color_range,
                               {
                                   .layout = vk::ImageLayout::eUndefined,
                                   .stages = { },
                                   .access = { },
                               },
                               {
                                   .layout = vk::ImageLayout::eColorAttachmentOptimal,
                                   .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                                   .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                               });

        record_image_barrier(cmd, pre_render);
    }

    // Assumes a preceding color-attachment write and no outstanding conflicting
    // accesses. Records the copy and host visibility barrier, not a wait.
    void record_readback(vk::CommandBuffer const cmd) const
    {
        record_image_readback_barriers(cmd,
                                       image,
                                       readback,
                                       vk::ImageAspectFlagBits::eColor,
                                       {
                                           .layout = vk::ImageLayout::eColorAttachmentOptimal,
                                           .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                                           .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                                       });
    }

    // Read only after the submission completing record_readback has finished.
    [[nodiscard]]
    std::vector<Rgba8> read_pixels() const
    {
        auto const extent = image.description().extent;
        std::vector<Rgba8> pixels(static_cast<std::size_t>(extent.width) * extent.height);

        readback.read_into(std::as_writable_bytes(std::span { pixels }));

        return pixels;
    }

    Image image;
    ImageView view;
    Buffer readback;
};

} // namespace cb::vulkan::test

#endif // CB_TEST_OFFSCREENCOLORTARGET_HPP
