#include "CylinderBank/vulkan/commands/record_and_wait.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/images/DepthTarget.hpp"
#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/ImageView.hpp"
#include "CylinderBank/vulkan/images/depth_format.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"
#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"
#include "make_test_pipeline.hpp"
#include "render_helpers.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

// Verifies that negotiation actually produces a usable resource
TEST_F(ValidatedVulkanMemory, CreatesSupportedDepthImageAndView)
{
    vk::Extent2D constexpr extent { .width = 64U, .height = 64U };

    auto const expected_format = negotiate_depth_format(_logical_device->physical_device(), extent);

    ASSERT_TRUE(expected_format.has_value());

    DepthTarget const depth_target {
        *_allocator,
        *_logical_device,
        {
            .extent = extent,
            .enable_readback = false,
        },
    };

    EXPECT_TRUE(depth_target.image().handle());
    EXPECT_TRUE(depth_target.view_handle());
    EXPECT_EQ(depth_target.extent(), extent);
    EXPECT_EQ(depth_target.format(), *expected_format);

    auto const &desc = depth_target.image().description();

    EXPECT_EQ(desc.usage, vk::ImageUsageFlagBits::eDepthStencilAttachment);
    EXPECT_EQ(desc.mip_levels, 1U);
    EXPECT_EQ(desc.array_layers, 1U);
}

// Enforces the pipeline configuration contract before Vulkan creation
TEST_F(ValidatedVulkanMemory, RejectsDepthTestWithoutDepthFormat)
{
    vk::Extent2D constexpr extent { .width = 64U, .height = 64U };

    // --------------------------------------------------------------------------------------------
    // build the color attachment

    Image const color_image {
        *_allocator,
        {
            .extent = extent,
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage =
                vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferSrc,
        },
    };

    auto const color_range =
        full_subresource_range(color_image.description(), vk::ImageAspectFlagBits::eColor);

    ImageView const color_view {
        *_logical_device,
        color_image,
        color_range,
    };

    // --------------------------------------------------------------------------------------------
    // skip the depth attachment

    // --------------------------------------------------------------------------------------------
    // fail to build the pipeline
    auto const shader_dir = std::filesystem::path { CB_COMPILED_SHADER_DIR };

    auto const vertex_code = load_spirv(shader_dir / "02depth_test.vert.spv");

    auto const fragment_code = load_spirv(shader_dir / "02depth_test.frag.spv");

    ShaderModule const vertex { *_logical_device, vertex_code };
    ShaderModule const fragment { *_logical_device, fragment_code };

    PipelineLayout const pipeline_layout { *_logical_device, { }, { } };

    GraphicsPipeline::Config const config {
        .layout = pipeline_layout.handle(),
        .vertex_shader = vertex.handle(),
        .fragment_shader = fragment.handle(),
        .color_format = color_image.description().format,
        .depth_test_enabled = true,
        .depth_format = { },
    };

    EXPECT_THROW((GraphicsPipeline { *_logical_device, config }), std::invalid_argument);
}

// Verifies normal depth testing, while covering for the painter's algorithm
namespace
{
enum class DrawOrder : uint8_t
{
    NearFirst,
    FarFirst,
};

class DepthRenderingTest : public ValidatedVulkanMemory,
                           public testing::WithParamInterface<DrawOrder>
{
};
}

TEST_P(DepthRenderingTest, OcclusionIsIndependentOfDrawOrder)
{
    vk::Extent2D constexpr extent { .width = 64U, .height = 64U };

    // --------------------------------------------------------------------------------------------
    // readback buffers and bytes
    std::array<Rgba8, extent.width * extent.height> color_bytes { };
    std::array<float, extent.width * extent.height> depth_bytes { };

    Buffer const color_readback {
        *_allocator,
        {
            .size = std::as_writable_bytes(std::span { color_bytes }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    Buffer const depth_readback {
        *_allocator,
        {
            .size = std::as_writable_bytes(std::span { depth_bytes }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    // --------------------------------------------------------------------------------------------
    // build the color attachment

    Image const color_image {
        *_allocator,
        {
            .extent = extent,
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage =
                vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferSrc,
        },
    };

    auto const color_range =
        full_subresource_range(color_image.description(), vk::ImageAspectFlagBits::eColor);

    ImageView const color_view {
        *_logical_device,
        color_image,
        color_range,
    };

    vk::RenderingAttachmentInfo const color_attachment {
        .imageView = color_view.handle(),
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue =
            vk::ClearValue {
                vk::ClearColorValue { std::array<float, 4U> { 0.0f, 0.0f, 0.0f, 1.0f } },
            },
    };

    // --------------------------------------------------------------------------------------------
    // build the depth attachment
    DepthTarget const depth_target {
        *_allocator,
        *_logical_device,
        {
            .extent = extent,
            .enable_readback = true,
        },
    };

    vk::RenderingAttachmentInfo const depth_attachment {
        .imageView = depth_target.view_handle(),
        .imageLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue =
            vk::ClearValue { vk::ClearDepthStencilValue { .depth = 1.0f, .stencil = 0U } },
    };

    // --------------------------------------------------------------------------------------------
    // build the pipeline
    auto const pipeline = make_test_pipeline(*_logical_device,
                                             color_image.description().format,
                                             depth_target.format(),
                                             "02depth_test.vert.spv",
                                             "02depth_test.frag.spv",
                                             { },
                                             { },
                                             { },
                                             { });

    // --------------------------------------------------------------------------------------------
    // other pipeline-y things
    vk::Viewport const viewport {
        .x = 0.0f,
        .y = 0.0f,
        .width = static_cast<float>(extent.width),
        .height = static_cast<float>(extent.height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };

    vk::Rect2D const scissor {
        .offset = { .x = 0, .y = 0 },
        .extent = extent,
    };

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            auto const pre_render =
                make_image_barrier(color_image.handle(),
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
            record_depth_barrier_for_clear(cmd, depth_target);

            vk::RenderingInfo const rendering {
                .renderArea = {
                    .offset = { .x = 0, .y = 0 },
                    .extent = extent,
                },
                .layerCount = 1U,
                .colorAttachmentCount = 1U,
                .pColorAttachments = &color_attachment,
                .pDepthAttachment = &depth_attachment,
            };

            cmd.beginRendering(rendering);

            cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());

            cmd.setViewport(0U, viewport);
            cmd.setScissor(0U, scissor);

            auto const draw_offsets =
                GetParam() == DrawOrder::NearFirst ? std::array { 3U, 0U } : std::array { 0U, 3U };

            for(auto const offset : draw_offsets)
            {
                cmd.draw(3U, 1U, offset, 0U);
            }

            cmd.endRendering();

            record_image_readback_barriers(
                cmd,
                color_image,
                color_readback,
                vk::ImageAspectFlagBits::eColor,
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                });

            record_image_readback_barriers(
                cmd,
                depth_target.image(),
                depth_readback,
                vk::ImageAspectFlagBits::eDepth,
                {
                    .layout = vk::ImageLayout::eDepthStencilAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eEarlyFragmentTests
                            | vk::PipelineStageFlagBits2::eLateFragmentTests,
                    .access = vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
                });
        });

    color_readback.read_into(std::as_writable_bytes(std::span { color_bytes }));

    auto const pixel_at =
        [&color_bytes](std::size_t const x, std::size_t const y) -> Rgba8 const &
        {
            return color_bytes.at(y * extent.width + x);
        };

    EXPECT_EQ(pixel_at(20U, 24U), red);
    EXPECT_EQ(pixel_at(32U, 24U), green);
    EXPECT_EQ(pixel_at(44U, 24U), green);
    EXPECT_EQ(pixel_at(4U, 4U), black);

    write_bmp("depth_color.bmp", extent.width, extent.height, color_bytes);

    depth_readback.read_into(std::as_writable_bytes(std::span { depth_bytes }));

    auto const depth_at =
        [&depth_bytes](std::size_t const x, std::size_t const y)
        {
            return depth_bytes.at(y * extent.width + x);
        };

    EXPECT_NEAR(depth_at(20U, 24U), 0.75f, 0.0001f);
    EXPECT_NEAR(depth_at(32U, 24U), 0.25f, 0.0001f);
    EXPECT_NEAR(depth_at(44U, 24U), 0.25f, 0.0001f);
    EXPECT_NEAR(depth_at(4U, 4U), 1.0f, 0.0001f);

    std::array<Rgba8, extent.width * extent.height> grayscale_depth { };

    std::ranges::transform(depth_bytes,
                           grayscale_depth.begin(),
                           [](float const depth) -> Rgba8
                           {
                               auto const value = static_cast<std::uint8_t>(
                                   std::lround(std::clamp(depth, 0.0f, 1.0f) * 255.0f));

                               return { value, value, value, 255U };
                           });

    write_bmp("depth_buffer.bmp", extent.width, extent.height, grayscale_depth);
}

INSTANTIATE_TEST_SUITE_P(DrawOrders,
                         DepthRenderingTest,
                         testing::Values(DrawOrder::NearFirst, DrawOrder::FarFirst),
                         [] (testing::TestParamInfo<DrawOrder> const &info)
                         {
                             return info.param == DrawOrder::NearFirst
                             ? "NearFirst"
                             : "FarFirst";
                         });

// Detects incorrect load operations or reuse of stale depth values
TEST_F(ValidatedVulkanMemory, ClearsDepthBetweenRenderingPasses)
{
        vk::Extent2D constexpr extent { .width = 64U, .height = 64U };

    // --------------------------------------------------------------------------------------------
    // readback buffers and bytes
    std::array<Rgba8, extent.width * extent.height> color_bytes { };

    Buffer const color_readback_a {
        *_allocator,
        {
            .size = std::as_writable_bytes(std::span { color_bytes }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    Buffer const color_readback_b {
        *_allocator,
        {
            .size = std::as_writable_bytes(std::span { color_bytes }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    // --------------------------------------------------------------------------------------------
    // build the color attachment

    Image const color_image {
        *_allocator,
        {
            .extent = extent,
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage =
                vk::ImageUsageFlagBits::eColorAttachment | vk::ImageUsageFlagBits::eTransferSrc,
        },
    };

    auto const color_range =
        full_subresource_range(color_image.description(), vk::ImageAspectFlagBits::eColor);

    ImageView const color_view {
        *_logical_device,
        color_image,
        color_range,
    };

    vk::RenderingAttachmentInfo const color_attachment {
        .imageView = color_view.handle(),
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue =
            vk::ClearValue {
                vk::ClearColorValue { std::array<float, 4U> { 0.0f, 0.0f, 0.0f, 1.0f } },
            },
    };

    // --------------------------------------------------------------------------------------------
    // build the depth attachment
    DepthTarget const depth_target {
        *_allocator,
        *_logical_device,
        {
            .extent = extent,
            .enable_readback = false,
        },
    };

    vk::RenderingAttachmentInfo const depth_attachment {
        .imageView = depth_target.view_handle(),
        .imageLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eDontCare,
        .clearValue =
            vk::ClearValue { vk::ClearDepthStencilValue { .depth = 1.0f, .stencil = 0U } },
    };

    // --------------------------------------------------------------------------------------------
    // build the pipeline
    auto const pipeline = make_test_pipeline(*_logical_device,
                                              color_image.description().format,
                                              depth_target.format(),
                                              "02depth_test.vert.spv",
                                              "02depth_test.frag.spv",
                                              { },
                                              { },
                                              { },
                                              { });

    // --------------------------------------------------------------------------------------------
    // other pipeline-y things
    vk::Viewport const viewport {
        .x = 0.0f,
        .y = 0.0f,
        .width = static_cast<float>(extent.width),
        .height = static_cast<float>(extent.height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };

    vk::Rect2D const scissor {
        .offset = { .x = 0, .y = 0 },
        .extent = extent,
    };

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            auto const pre_render =
                make_image_barrier(color_image.handle(),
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
            record_depth_barrier_for_clear(cmd, depth_target);

            vk::RenderingInfo const rendering {
                .renderArea = {
                    .offset = { .x = 0, .y = 0 },
                    .extent = extent,
                },
                .layerCount = 1U,
                .colorAttachmentCount = 1U,
                .pColorAttachments = &color_attachment,
                .pDepthAttachment = &depth_attachment,
            };

            cmd.beginRendering(rendering);

            cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());

            cmd.setViewport(0U, viewport);
            cmd.setScissor(0U, scissor);

            // draw the near triangle
            cmd.draw(3U, 1U, 3U, 0U);

            cmd.endRendering();

            record_image_readback_barriers(
                cmd,
                color_image,
                color_readback_a,
                vk::ImageAspectFlagBits::eColor,
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                });

            // transition the color image for the next "render pass"
            auto const pre_second_render = make_image_barrier(
                color_image.handle(),
                color_range,
                {
                    .layout = vk::ImageLayout::eTransferSrcOptimal,
                    .stages = vk::PipelineStageFlagBits2::eCopy,
                    .access = vk::AccessFlagBits2::eTransferRead,
                },
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                }
            );

            record_image_barrier(cmd, pre_second_render);
            record_depth_barrier_for_clear(cmd, depth_target);

            cmd.beginRendering(rendering);

            cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());

            cmd.setViewport(0U, viewport);
            cmd.setScissor(0U, scissor);

            // draw the far triangle
            cmd.draw(3U, 1U, 0U, 0U);

            cmd.endRendering();

            record_image_readback_barriers(
                cmd,
                color_image,
                color_readback_b,
                vk::ImageAspectFlagBits::eColor,
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                });
        });

    auto const pixel_at =
        [&color_bytes](std::size_t const x, std::size_t const y) -> Rgba8 const &
        {
            return color_bytes.at(y * extent.width + x);
        };

    color_readback_a.read_into(std::as_writable_bytes(std::span { color_bytes }));
    EXPECT_EQ(pixel_at(20U, 24U), black);
    EXPECT_EQ(pixel_at(32U, 24U), green);
    EXPECT_EQ(pixel_at(44U, 24U), green);
    EXPECT_EQ(pixel_at(4U, 4U), black);

    color_readback_b.read_into(std::as_writable_bytes(std::span { color_bytes }));
    EXPECT_EQ(pixel_at(20U, 24U), red);
    EXPECT_EQ(pixel_at(32U, 24U), red);
    EXPECT_EQ(pixel_at(44U, 24U), black);
    EXPECT_EQ(pixel_at(4U,  4U), black);
}

// Preserves the established color-only rendering path.
TEST_F(ValidatedVulkanMemory, RendersWithoutDepthAttachment)
{
    vk::Extent2D constexpr extent { .width = 64U, .height = 64U };

    // --------------------------------------------------------------------------------------------
    // readback buffers and bytes
    std::array<Rgba8, extent.width * extent.height> color_bytes { };

    Buffer const color_readback {
        *_allocator,
        {
            .size = std::as_writable_bytes(std::span { color_bytes }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    // --------------------------------------------------------------------------------------------
    // build the color attachment

    Image const color_image {
        *_allocator,
        {
            .extent = extent,
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage =
                vk::ImageUsageFlagBits::eColorAttachment
                | vk::ImageUsageFlagBits::eTransferSrc,
        },
    };

    auto const color_range =
        full_subresource_range(color_image.description(), vk::ImageAspectFlagBits::eColor);

    ImageView const color_view {
        *_logical_device,
        color_image,
        color_range,
    };

    vk::RenderingAttachmentInfo const color_attachment {
        .imageView = color_view.handle(),
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue =
            vk::ClearValue {
                vk::ClearColorValue { std::array<float, 4U> { 0.0f, 0.0f, 0.0f, 1.0f } },
            },
    };

    // --------------------------------------------------------------------------------------------
    // skip the depth attachment

    // --------------------------------------------------------------------------------------------
    // build the pipeline
    auto const pipeline = make_test_pipeline(*_logical_device,
                                              color_image.description().format,
                                              vk::Format::eUndefined,
                                              "02depth_test.vert.spv",
                                              "02depth_test.frag.spv",
                                              { },
                                              { },
                                              { },
                                              { });

    // --------------------------------------------------------------------------------------------
    // other pipeline-y things
    vk::Viewport const viewport {
        .x = 0.0f,
        .y = 0.0f,
        .width = static_cast<float>(extent.width),
        .height = static_cast<float>(extent.height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };

    vk::Rect2D const scissor {
        .offset = { .x = 0, .y = 0 },
        .extent = extent,
    };

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            auto const pre_render =
                make_image_barrier(color_image.handle(),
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

            vk::RenderingInfo const rendering {
                .renderArea = {
                    .offset = { .x = 0, .y = 0 },
                    .extent = extent,
                },
                .layerCount = 1U,
                .colorAttachmentCount = 1U,
                .pColorAttachments = &color_attachment,
                .pDepthAttachment = nullptr,
            };

            cmd.beginRendering(rendering);

            cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());

            cmd.setViewport(0U, viewport);
            cmd.setScissor(0U, scissor);

            cmd.draw(3U, 1U, 3U, 0U);
            cmd.draw(3U, 1U, 0U, 0U);

            cmd.endRendering();

            record_image_readback_barriers(
                cmd,
                color_image,
                color_readback,
                vk::ImageAspectFlagBits::eColor,
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                });
        });

    color_readback.read_into(std::as_writable_bytes(std::span { color_bytes }));

    auto const pixel_at =
        [&color_bytes](std::size_t const x, std::size_t const y) -> Rgba8 const &
        {
            return color_bytes.at(y * extent.width + x);
        };

    EXPECT_EQ(pixel_at(20U, 24U), red);
    EXPECT_EQ(pixel_at(32U, 24U), red);
    EXPECT_EQ(pixel_at(44U, 24U), green);
    EXPECT_EQ(pixel_at(4U, 4U), black);
}

} // namespace cb::vulkan