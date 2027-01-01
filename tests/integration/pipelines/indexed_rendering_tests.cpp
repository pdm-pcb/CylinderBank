#include "CylinderBank/vulkan/commands/record_and_wait.hpp"
#include "GPUMesh.hpp"
#include "MeshData.hpp"
#include "MeshVertexFormat.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"
#include "rendering/OffscreenColorTarget.hpp"
#include "rendering/make_test_pipeline.hpp"
#include "rendering/pixels.hpp"

#include <gtest/gtest.h>

#include <type_traits>
#include <array>
#include <utility>
#include <vulkan/vulkan.hpp>

static_assert(!std::is_default_constructible_v<cb::sandbox::GPUMesh>);

static_assert(!std::is_copy_constructible_v<cb::sandbox::GPUMesh>);
static_assert(!std::is_copy_assignable_v<cb::sandbox::GPUMesh>);

static_assert(std::is_nothrow_move_constructible_v<cb::sandbox::GPUMesh>);
static_assert(std::is_nothrow_move_assignable_v<cb::sandbox::GPUMesh>);

static_assert(std::is_nothrow_destructible_v<cb::sandbox::GPUMesh>);

namespace cb::vulkan
{

TEST_F(ValidatedVulkanMemory, UploadsAndTransfersMeshOwnershipWithoutLeaking)
{
    auto const baseline = allocation_count();

    {
        auto mesh_a = cb::sandbox::upload_mesh(*_logical_device,
                                               *_allocator,
                                               cb::sandbox::make_plane());

        // Only the GPU vertex and index buffers survive upload.
        EXPECT_EQ(allocation_count(), baseline + 2U);

        auto const vertex_handle = mesh_a.vertex_buffer().handle();
        auto const index_handle = mesh_a.index_buffer().handle();
        auto const index_count = mesh_a.index_count();

        ASSERT_TRUE(vertex_handle);
        ASSERT_TRUE(index_handle);
        ASSERT_GT(index_count, 0U);

        auto const expect_original = [&](cb::sandbox::GPUMesh const &mesh)
        {
            EXPECT_EQ(mesh.vertex_buffer().handle(), vertex_handle);
            EXPECT_EQ(mesh.index_buffer().handle(), index_handle);
            EXPECT_EQ(mesh.index_count(), index_count);
        };

        auto const expect_moved_from = [](cb::sandbox::GPUMesh const &mesh)
        {
            EXPECT_FALSE(mesh.vertex_buffer().handle());
            EXPECT_FALSE(mesh.index_buffer().handle());
            EXPECT_EQ(mesh.index_count(), 0U);
        };

        auto mesh_b { std::move(mesh_a) };

        expect_moved_from(mesh_a);
        expect_original(mesh_b);
        EXPECT_EQ(allocation_count(), baseline + 2U);

        auto mesh_c = cb::sandbox::upload_mesh(*_logical_device,
                                               *_allocator,
                                               cb::sandbox::make_cube());

        EXPECT_EQ(allocation_count(), baseline + 4U);

        mesh_c = std::move(mesh_b);

        // Move assignment releases the destination's previous resources.
        expect_moved_from(mesh_b);
        expect_original(mesh_c);
        EXPECT_EQ(allocation_count(), baseline + 2U);

        mesh_c.operator=(std::move(mesh_c));

        expect_original(mesh_c);
        EXPECT_EQ(allocation_count(), baseline + 2U);
    }

    EXPECT_EQ(allocation_count(), baseline);
}

TEST_F(ValidatedVulkanMemory, DrawsIndexed)
{
    vk::Extent2D constexpr extent { .width = 64U, .height = 64U };

    test::OffscreenColorTarget const target { *_logical_device, *_allocator, extent };

    vk::RenderingAttachmentInfo const color_attachment {
        .imageView = target.view.handle(),
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue =
            vk::ClearValue {
            vk::ClearColorValue { std::array<float, 4U> { 0.0f, 0.0f, 0.0f, 1.0f } },
        },
    };

    // --------------------------------------------------------------------------------------------
    // build the pipeline
    auto const pipeline = test::make_test_pipeline(*_logical_device,
                                                   test::OffscreenColorTarget::format,
                                                   vk::Format::eUndefined,
                                                   "03procedural_mesh.vert.spv",
                                                   "03procedural_mesh.frag.spv",
                                                   cb::sandbox::vertex_bindings,
                                                   cb::sandbox::vertex_attributes,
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

    // --------------------------------------------------------------------------------------------
    // upload the quad, but mess it up first
    auto plane_cpu = cb::sandbox::make_plane();

    std::swap(plane_cpu.vertices[0U], plane_cpu.vertices[1U]);
    for(auto &index : plane_cpu.indices)
    {
        if(index == 0U)
        {
            index = 1U;
        }
        else if(index == 1U)
        {
            index = 0U;
        }
    }

    auto const plane = cb::sandbox::upload_mesh(*_logical_device, *_allocator, plane_cpu);

    record_and_wait(
        *_logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            target.prepare_color(cmd);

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

            cmd.bindVertexBuffers(0U,
                                  plane.vertex_buffer().handle(),
                                  vk::DeviceSize { 0U });

            cmd.bindIndexBuffer(plane.index_buffer().handle(),
                               0U,
                                vk::IndexType::eUint32);

            cmd.drawIndexed(plane.index_count(),
                            1U,
                            0U,
                            0,
                            0U);

            cmd.endRendering();

            target.record_readback(cmd);
        });

    auto const color_bytes = target.read_pixels();

    test::expect_pixel(color_bytes, extent.width, extent.height, 8U, 13U, test::black);
    test::expect_pixel(color_bytes, extent.width, extent.height, 52U, 61U, test::black);

    test::expect_pixel(color_bytes,
                       extent.width,
                       extent.height,
                       16U,
                       16U,
                       test::Rgba8 { 188U, 0U, 3U, 255U },
                       2);

    test::expect_pixel(color_bytes,
                       extent.width,
                       extent.height,
                       47U,
                       16U,
                       test::Rgba8 { 3U, 185U, 3U, 255U },
                       2);

    test::expect_pixel(color_bytes,
                       extent.width,
                       extent.height,
                       40U,
                       24U,
                       test::Rgba8 { 45U, 96U, 51U, 255U },
                       2);

    test::expect_pixel(color_bytes,
                       extent.width,
                       extent.height,
                       22U,
                       35U,
                       test::Rgba8 { 101U, 26U, 65U, 255U },
                       2);

    test::write_bmp("indexed_quad.bmp", extent.width, extent.height, color_bytes);
}

} // namespace cb::vulkan
