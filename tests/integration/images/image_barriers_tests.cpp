#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/commands/record_and_wait.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"

#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST_F(ValidatedVulkanMemory, TransitionsImageLayout)
{
    Image const image {
        *_allocator,
        {
            .extent = { 64U, 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eTransferDst,
        },
    };

    auto const range = full_subresource_range(
        image.description(),
        vk::ImageAspectFlagBits::eColor);

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            auto const barrier = make_image_barrier(
                image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                });

            record_image_barrier(cmd, barrier);
        });
}

} // namespace cb::vulkan