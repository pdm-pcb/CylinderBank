#ifndef CB_TEST_IMAGE_READBACK_HPP
#define CB_TEST_IMAGE_READBACK_HPP

#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"

#include <vulkan/vulkan.hpp>

namespace cb::vulkan::test
{

// Copies mip zero of a single-layer 2D image into the supplied buffer.
// The caller supplies the actual producer scope and waits before host access.
inline void record_image_readback_barriers(vk::CommandBuffer const cmd,
                                           Image const &image,
                                           Buffer const &readback,
                                           vk::ImageAspectFlagBits aspect,
                                           ImageAccessScope const &source)
{
    auto const full_range = full_subresource_range(image.description(), aspect);

    auto const pre_readback = make_image_barrier(
        image.handle(),
        full_range,
        source,
        {
            .layout   = vk::ImageLayout::eTransferSrcOptimal,
            .stages   = vk::PipelineStageFlagBits2::eCopy,
            .access = vk::AccessFlagBits2::eTransferRead,
        }
    );

    record_image_barrier(cmd, pre_readback);

    vk::ImageSubresourceLayers const subresource = {
        .aspectMask = aspect,
        .mipLevel = 0U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    vk::Extent3D const extent = {
        .width = image.description().extent.width,
        .height = image.description().extent.height,
        .depth = 1U,
    };

    vk::BufferImageCopy2 const copy_region {
        .bufferOffset = 0U,
        .bufferRowLength = 0U,
        .bufferImageHeight = 0U,
        .imageSubresource = subresource,
        .imageOffset = { .x = 0, .y = 0, .z = 0 },
        .imageExtent = extent,
    };

    vk::CopyImageToBufferInfo2 const copy_info {
        .srcImage= image.handle(),
        .srcImageLayout = vk::ImageLayout::eTransferSrcOptimal,
        .dstBuffer = readback.handle(),
        .regionCount = 1U,
        .pRegions = &copy_region,
    };

    cmd.copyImageToBuffer2(copy_info);

    vk::BufferMemoryBarrier2 const pre_host_read {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eHost,
        .dstAccessMask = vk::AccessFlagBits2::eHostRead,

        .srcQueueFamilyIndex=  vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex=  vk::QueueFamilyIgnored,

        .buffer = readback.handle(),
        .offset = 0U,
        .size = readback.size(),
    };

    vk::DependencyInfo const dependency_info {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &pre_host_read,
    };

    cmd.pipelineBarrier2(dependency_info);
}

} // namespace cb::vulkan::test

#endif // CB_TEST_IMAGE_READBACK_HPP
