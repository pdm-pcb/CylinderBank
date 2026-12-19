#ifndef CYLINDERBANK_VULKAN_IMAGES_IMAGE_BARRIERS_HPP
#define CYLINDERBANK_VULKAN_IMAGES_IMAGE_BARRIERS_HPP

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

struct ImageAccessScope final
{
    vk::ImageLayout layout { };
    vk::PipelineStageFlags2 stages { };
    vk::AccessFlags2 accesses { };
};

[[nodiscard]] constexpr
vk::ImageMemoryBarrier2 make_image_barrier(vk::Image const image,
                                           vk::ImageSubresourceRange const &range,
                                           ImageAccessScope const &source,
                                           ImageAccessScope const &destination) noexcept
{
    return {
        .srcStageMask = source.stages,
        .srcAccessMask = source.accesses,
        .dstStageMask = destination.stages,
        .dstAccessMask = destination.accesses,
        .oldLayout = source.layout,
        .newLayout = destination.layout,
        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,
        .image = image,
        .subresourceRange = range,
    };
}

void record_image_barrier(vk::CommandBuffer cmd, vk::ImageMemoryBarrier2 const& barrier) noexcept;

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_IMAGES_IMAGE_BARRIERS_HPP