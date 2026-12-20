#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/ImageView.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"

#include <array>
#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST_F(ValidatedVulkanMemory, ClearsColorAttachment)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eColorAttachment,
        },
    };

    auto const range = full_subresource_range(image.description(), vk::ImageAspectFlagBits::eColor);

    ImageView const view { *_logical_device, image, range };

    record_and_wait(
        [&](vk::CommandBuffer const cmd)
        {
            auto const pre_render = make_image_barrier(
                image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .accesses = { },
                },
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .accesses = vk::AccessFlagBits2::eColorAttachmentWrite,
                }
            );

            record_image_barrier(cmd, pre_render);

            vk::RenderingAttachmentInfo const color_attachment {
                .imageView = view.handle(),
                .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
                .loadOp = vk::AttachmentLoadOp::eClear,
                .storeOp = vk::AttachmentStoreOp::eStore,
                .clearValue = vk::ClearValue {
                    vk::ClearColorValue { std::array<float, 4> { 0.0f, 0.0f, 0.0f, 1.0f } },
                },
            };

            vk::RenderingInfo const rendering {
            .renderArea = {
                .offset = { .x = 0, .y = 0 },
                .extent = image.description().extent,
            },
            .layerCount = 1U,
            .colorAttachmentCount = 1U,
            .pColorAttachments = &color_attachment,
        };

            cmd.beginRendering(rendering);

            cmd.endRendering();
        }
    );
}

} // namespace cb::vulkan