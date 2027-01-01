#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/ImageView.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"

#include "CylinderBank/vulkan/commands/record_and_wait.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"
#include "rendering/OffscreenColorTarget.hpp"
#include "rendering/make_triangle_pipeline.hpp"
#include "rendering/pixels.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include <span>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST_F(ValidatedVulkanMemory, ClearsColorAttachment)
{
    std::uint32_t constexpr width = 64U;
    std::uint32_t constexpr height = 64U;

    test::OffscreenColorTarget const target {
        *_logical_device,
        *_allocator,
        { .width = width, .height = height },
    };

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            target.prepare_color(cmd);

            vk::RenderingAttachmentInfo const color_attachment_info {
                .imageView = target.view.handle(),
                .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
                .loadOp = vk::AttachmentLoadOp::eClear,
                .storeOp = vk::AttachmentStoreOp::eStore,
                .clearValue = vk::ClearValue {
                    vk::ClearColorValue { std::array<float, 4> { 0.0f, 1.0f, 0.0f, 1.0f } },
                },
            };

            vk::RenderingInfo const rendering_info {
                .renderArea = {
                    .offset = { .x = 0, .y = 0 },
                    .extent = target.image.description().extent,
                },
                .layerCount = 1U,
                .colorAttachmentCount = 1U,
                .pColorAttachments = &color_attachment_info,
            };

            cmd.beginRendering(rendering_info);

            cmd.endRendering();

            target.record_readback(cmd);
        }
    );

    auto const actual = target.read_pixels();

    for(std::size_t i = 0U; i < actual.size(); ++i)
    {
        ASSERT_EQ(actual[i], test::green) << "Pixel index: " << i;
    }
}

TEST_F(ValidatedVulkanMemory, ClearsAssymetricPartialRenderArea)
{
    std::uint32_t constexpr width = 64U;
    std::uint32_t constexpr height = 64U;

    test::OffscreenColorTarget const target {
        *_logical_device,
        *_allocator,
        { .width = width, .height = height },
        vk::ImageUsageFlagBits::eTransferDst,
    };

    auto const range = full_subresource_range(target.image.description(),
                                              vk::ImageAspectFlagBits::eColor);

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            auto const pre_clear = make_image_barrier(
                target.image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .access = { },
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                }
            );

            record_image_barrier(cmd, pre_clear);

            vk::ClearColorValue constexpr clear_color {
                std::array<float, 4U> { { 0.0f, 0.0f, 0.0f, 1.0f } }
            };

            cmd.clearColorImage(
                target.image.handle(),
                vk::ImageLayout::eTransferDstOptimal,
                clear_color,
                range
            );

            auto const pre_render = make_image_barrier(
                target.image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                },
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                }
            );

            record_image_barrier(cmd, pre_render);

            vk::RenderingAttachmentInfo const color_attachment_info {
                .imageView = target.view.handle(),
                .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
                .loadOp = vk::AttachmentLoadOp::eClear,
                .storeOp = vk::AttachmentStoreOp::eStore,
                .clearValue = vk::ClearValue {
                    vk::ClearColorValue { std::array<float, 4> { 1.0f, 0.0f, 0.0f, 1.0f } },
                },
            };

            vk::RenderingInfo const rendering_info {
                .renderArea = {
                    .offset = { .x = 8, .y = 20 },
                    .extent = { .width = 40, .height = 16 },
                },
                .layerCount = 1U,
                .colorAttachmentCount = 1U,
                .pColorAttachments = &color_attachment_info,
            };

            cmd.beginRendering(rendering_info);

            cmd.endRendering();

            target.record_readback(cmd);
        }
    );

    auto const actual = target.read_pixels();

    for(auto y = 0U; y < height; ++y)
    {
        for(auto x = 0U; x < width; ++x)
        {
            auto const pixel = actual[y * width + x];

            if((x >= 8U && x <= 47U) && (y >= 20U && y <= 35U))
            {
                ASSERT_EQ(pixel, test::red) << "Pixel (" << x << ", " << y << ")";
            }
            else
            {
                ASSERT_EQ(pixel, test::black) << "Pixel (" << x << ", " << y << ")";
            }
        }
    }
}

TEST_F(ValidatedVulkanMemory, DrawsTriangle)
{
    std::uint32_t constexpr width = 64U;
    std::uint32_t constexpr height = 64U;

    test::OffscreenColorTarget const target {
        *_logical_device,
        *_allocator,
        { .width = width, .height = height },
    };

    auto const pipeline = test::make_test_pipeline(*_logical_device,
                                                   test::OffscreenColorTarget::format,
                                                   vk::Format::eUndefined,
                                                   "01triangle.vert.spv",
                                                   "01triangle.frag.spv",
                                                   { },
                                                   { },
                                                   { },
                                                   { });

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            target.prepare_color(cmd);

            vk::RenderingAttachmentInfo const color_attachment {
                .imageView = target.view.handle(),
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
                    .extent = target.image.description().extent,
                },
                .layerCount = 1U,
                .colorAttachmentCount = 1U,
                .pColorAttachments = &color_attachment,
            };

            vk::Viewport const viewport {
                .x = 0.0f,
                .y = 0.0f,
                .width = static_cast<float>(target.image.description().extent.width),
                .height = static_cast<float>(target.image.description().extent.height),
                .minDepth = 0.0f,
                .maxDepth = 1.0f,
            };

            vk::Rect2D const scissor {
                .offset = { .x = 0, .y = 0 },
                .extent = target.image.description().extent,
            };

            cmd.beginRendering(rendering);
            cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());
            cmd.setViewport(0U, viewport);
            cmd.setScissor(0U, scissor);
            cmd.draw(3U,1U,0U,0U);
            cmd.endRendering();

            target.record_readback(cmd);
        });

    auto const actual = target.read_pixels();

    // Pixels interior to the triangle
    test::expect_pixel(actual, width, height, 32U, 32U, test::magenta);
    test::expect_pixel(actual, width, height, 24U, 20U, test::magenta);
    test::expect_pixel(actual, width, height, 40U, 20U, test::magenta);
    test::expect_pixel(actual, width, height, 32U, 43U, test::magenta);

    // Pixels from the cleared background
    test::expect_pixel(actual, width, height, 0U,   0U, test::black);
    test::expect_pixel(actual, width, height, 63U,  0U, test::black);
    test::expect_pixel(actual, width, height, 0U,  63U, test::black);
    test::expect_pixel(actual, width, height, 63U, 63U, test::black);

    // Cleared background pixels nearer the triangle
    test::expect_pixel(actual, width, height, 20U, 40U, test::black);
    test::expect_pixel(actual, width, height, 24U, 43U, test::black);
    test::expect_pixel(actual, width, height, 32U, 52U, test::black);

    // Run through and check that nothing else snuck in there, counting pixels for later
    uint32_t magenta_pixels = 0U;

    for(auto y = 0U; y < height; ++y)
    {
        for (std::size_t x = 0U; x < width; ++x)
        {
            auto const pixel = actual[y * width + x];
            ASSERT_TRUE(pixel == test::black || pixel == test::magenta)
                << "Unexpected color at pixel at ( " << x << ", " << y << ")";

            if(pixel == test::magenta)
            {
                magenta_pixels += 1U;
            }
        }
    }

    // Given a 64x64 image, and a 32px base and width, the "ideal" number of pixels of the
    // triangle are 0.5*(32*32)=512. Then 512/4096 total pixels is 12.5% magenta. But every
    // device will vary, so the below test allows for 11.5% to 13.5% magenta.
    auto const pixel_ratio =
        static_cast<float>(magenta_pixels) / static_cast<float>(actual.size());
    EXPECT_NEAR(pixel_ratio, 0.125f, 0.01f);

    test::write_bmp("triangle.bmp", width, height, actual);
}

TEST_F(ValidatedVulkanMemory, ReusesPipelineAcrossRenderTargets)
{
    vk::Extent2D constexpr extent_a { .width = 64U, .height = 64U };
    vk::Extent2D constexpr extent_b { .width = 128U, .height = 64U };

    test::OffscreenColorTarget const target_a { *_logical_device, *_allocator, extent_a };
    test::OffscreenColorTarget const target_b { *_logical_device, *_allocator, extent_b };

    // Pipeline
    auto const pipeline = test::make_test_pipeline(*_logical_device,
                                             test::OffscreenColorTarget::format,
                                             vk::Format::eUndefined,
                                             "01triangle.vert.spv",
                                             "01triangle.frag.spv",
                                             { },
                                             { },
                                             { },
                                             { });

    // Lambda for recording the draw call while sharing the pipeline
    auto const record_triangle_into_target =
        [&pipeline](vk::CommandBuffer const cmd,
                    test::OffscreenColorTarget const &target)
        {
            target.prepare_color(cmd);

            vk::RenderingAttachmentInfo const color_attachment {
                .imageView = target.view.handle(),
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
                    .extent = target.image.description().extent,
                },
                .layerCount = 1U,
                .colorAttachmentCount = 1U,
                .pColorAttachments = &color_attachment,
            };

            vk::Viewport const viewport {
                .x = 0.0f,
                .y = 0.0f,
                .width = static_cast<float>(target.image.description().extent.width),
                .height = static_cast<float>(target.image.description().extent.height),
                .minDepth = 0.0f,
                .maxDepth = 1.0f,
            };

            vk::Rect2D const scissor {
                .offset = { .x = 0, .y = 0 },
                .extent = target.image.description().extent,
            };

            cmd.beginRendering(rendering);
            cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());
            cmd.setViewport(0U, viewport);
            cmd.setScissor(0U, scissor);
            cmd.draw(3U,1U,0U,0U);
            cmd.endRendering();
        };

    // Preparing a lambda to capture everything as in DrawsTriangle, but we're
    // only concerned about the ratio of pixel colors this time
    auto const test_pixels = [](std::span<test::Rgba8 const> const actual,
                                std::size_t const width,
                                std::size_t const height)
    {
        std::uint32_t magenta_pixels = 0U;

        for(auto y = 0U; y < height; ++y)
        {
            for (std::size_t x = 0U; x < width; ++x)
            {
                auto const pixel = actual[y * width + x];
                ASSERT_TRUE(pixel == test::black || pixel == test::magenta)
                    << "Unexpected color in target a at pixel at ( " << x << ", " << y << ")";

                if(pixel == test::magenta)
                {
                    magenta_pixels += 1U;
                }
            }
        }

        auto const pixel_ratio =
            static_cast<float>(magenta_pixels) / static_cast<float>(actual.size());
        EXPECT_NEAR(pixel_ratio, 0.125f, 0.01f);
    };

    // First draw call and readback
    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            record_triangle_into_target(cmd, target_a);

            target_a.record_readback(cmd);
        });

    auto const actual_a = target_a.read_pixels();
    test_pixels(actual_a, extent_a.width, extent_a.height);

    // Second draw call and readback
    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            record_triangle_into_target(cmd, target_b);

            target_b.record_readback(cmd);
        });

    auto const actual_b = target_b.read_pixels();
    test_pixels(actual_b, extent_b.width, extent_b.height);
}

} // namespace cb::vulkan