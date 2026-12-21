#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/ImageView.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"
#include "make_triangle_pipeline.hpp"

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

TEST_F(ValidatedVulkanMemory, ClearsPartialRenderArea)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eColorAttachment
                     | vk::ImageUsageFlagBits::eTransferDst
                     | vk::ImageUsageFlagBits::eTransferSrc,
        },
    };

    auto const full_range = full_subresource_range(image.description(), vk::ImageAspectFlagBits::eColor);

    ImageView const view { *_logical_device, image, full_range };

    record_and_wait(
        [&](vk::CommandBuffer const cmd)
        {
            auto const pre_clear = make_image_barrier(
                image.handle(),
                full_range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .accesses = { },
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .accesses = vk::AccessFlagBits2::eTransferWrite,
                }
            );

            record_image_barrier(cmd, pre_clear);

            vk::ClearColorValue constexpr clear_color {
                std::array<float, 4U> { { 0.0f, 0.0f, 0.0f, 1.0f } }
            };

            cmd.clearColorImage(
                image.handle(),
                vk::ImageLayout::eTransferDstOptimal,
                clear_color,
                full_range
            );

            auto const pre_render = make_image_barrier(
                image.handle(),
                full_range,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .accesses = vk::AccessFlagBits2::eTransferWrite,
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
                    vk::ClearColorValue { std::array<float, 4> { 1.0f, 0.0f, 0.0f, 1.0f } },
                },
            };

            vk::RenderingInfo const rendering {
                .renderArea = {
                    .offset = { .x = 16, .y = 16 },
                    .extent = { .width = 32, .height = 32 },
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

TEST_F(ValidatedVulkanMemory, DrawsTriangle)
{
    // 1. Create a 64 x 64 color attachment image
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eColorAttachment,
        },
    };

    // 2. Create its image view
    auto const range =
        full_subresource_range(image.description(), vk::ImageAspectFlagBits::eColor);
    ImageView const view { *_logical_device, image, range };

    // 3. Create an empty layout and a pipeline using the test shaders
    PipelineLayout const pipeline_layout { *_logical_device };
    auto const pipeline = make_triangle_pipeline(*_logical_device,
                                                 pipeline_layout,
                                                 vk::Format::eR8G8B8A8Unorm);

    record_and_wait([&](vk::CommandBuffer const cmd)
    {
        // 4. Transition into a color attachment layout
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

        // 5. Describe the new color attachment for the renderer to being using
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

        // 6. Begin rendering
        cmd.beginRendering(rendering);

        // 7. Bind the pipeline
        cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());

        // 8. Set the dynamic viewport and scissor
        vk::Viewport const viewport {
            .x = 0.0f,
            .y = 0.0f,
            .width = static_cast<float>(image.description().extent.width),
            .height = static_cast<float>(image.description().extent.height),
            .minDepth = 0.0f,
            .maxDepth = 1.0f,
        };

        cmd.setViewport(0U, viewport);

        vk::Rect2D const scissor {
            .offset = { .x = 0, .y = 0 },
            .extent = image.description().extent,
        };

        cmd.setScissor(0U, scissor);

        // 9. Draw three vertices and one instance
        cmd.draw(
            3U, // vertex count
            1U, // instance count
            0U, // first vertex
            0U  // first instance
        );

        // 10. End rendering.
        cmd.endRendering();
    });
}

TEST_F(ValidatedVulkanMemory, ReusesPipelineAcrossRenderTargets)
{
    // First image, range, and layout
    Image const image_a {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eColorAttachment,
        },
    };
    auto const range_a =
        full_subresource_range(image_a.description(), vk::ImageAspectFlagBits::eColor);
    ImageView const view_a { *_logical_device, image_a, range_a };


    // Second image, range, and layout
    Image const image_b {
        *_allocator,
        {
            .extent = { .width = 128U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eColorAttachment,
        },
    };
    auto const range_b =
        full_subresource_range(image_b.description(), vk::ImageAspectFlagBits::eColor);
    ImageView const view_b { *_logical_device, image_b, range_b };


    // Pipeline
    PipelineLayout const pipeline_layout { *_logical_device };
    auto const pipeline = make_triangle_pipeline(*_logical_device,
                                                 pipeline_layout,
                                                 vk::Format::eR8G8B8A8Unorm);

    // First draw call
    record_and_wait([&](vk::CommandBuffer const cmd)
    {
        auto const pre_render = make_image_barrier(
            image_a.handle(),
            range_a,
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
            .imageView = view_a.handle(),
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
                .extent = image_a.description().extent,
            },
            .layerCount = 1U,
            .colorAttachmentCount = 1U,
            .pColorAttachments = &color_attachment,
        };

        cmd.beginRendering(rendering);

        cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());

        vk::Viewport const viewport {
            .x = 0.0f,
            .y = 0.0f,
            .width = static_cast<float>(image_a.description().extent.width),
            .height = static_cast<float>(image_a.description().extent.height),
            .minDepth = 0.0f,
            .maxDepth = 1.0f,
        };

        cmd.setViewport(0U, viewport);

        vk::Rect2D const scissor {
            .offset = { .x = 0, .y = 0 },
            .extent = image_a.description().extent,
        };

        cmd.setScissor(0U, scissor);

        cmd.draw(3U,1U,0U,0U);

        cmd.endRendering();
    });

    // Second draw call
    record_and_wait([&](vk::CommandBuffer const cmd)
    {
        auto const pre_render = make_image_barrier(
            image_b.handle(),
            range_b,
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
            .imageView = view_b.handle(),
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
                .extent = image_b.description().extent,
            },
            .layerCount = 1U,
            .colorAttachmentCount = 1U,
            .pColorAttachments = &color_attachment,
        };

        cmd.beginRendering(rendering);

        cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());

        vk::Viewport const viewport {
            .x = 0.0f,
            .y = 0.0f,
            .width = static_cast<float>(image_b.description().extent.width),
            .height = static_cast<float>(image_b.description().extent.height),
            .minDepth = 0.0f,
            .maxDepth = 1.0f,
        };

        cmd.setViewport(0U, viewport);

        vk::Rect2D const scissor {
            .offset = { .x = 0, .y = 0 },
            .extent = image_b.description().extent,
        };

        cmd.setScissor(0U, scissor);

        cmd.draw(3U,1U,0U,0U);

        cmd.endRendering();
    });
}

} // namespace cb::vulkan