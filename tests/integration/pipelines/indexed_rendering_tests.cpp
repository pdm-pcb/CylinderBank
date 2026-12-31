#include "CylinderBank/vulkan/commands/record_and_wait.hpp"
#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/ImageView.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"
#include "GPUMesh.hpp"
#include "MeshData.hpp"
#include "MeshVertexFormat.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"
#include "make_test_pipeline.hpp"
#include "render_helpers.hpp"

#include <gtest/gtest.h>

#include <type_traits>
#include <array>
#include <cstddef>
#include <span>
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

TEST_F(ValidatedVulkanMemory, ReleasesStagingResourcesAfterUpload)
{
    auto const baseline = allocation_count();

    {
        auto const mesh = cb::sandbox::upload_mesh(*_logical_device,
                                                   *_allocator,
                                                   cb::sandbox::make_cube());
        EXPECT_EQ(allocation_count(), baseline + 2U);
    }

    EXPECT_EQ(allocation_count(), baseline);
}

TEST_F(ValidatedVulkanMemory, MoveConstructsGPUMesh)
{
    auto mesh_a = cb::sandbox::upload_mesh(*_logical_device,
                                           *_allocator,
                                           cb::sandbox::make_plane());

    auto const original_vertex_buffer_handle = mesh_a.vertex_buffer().handle();
    auto const original_index_buffer_handle = mesh_a.index_buffer().handle();
    auto const original_index_count = mesh_a.index_count();

    auto const mesh_b { std::move(mesh_a) };

    EXPECT_EQ(mesh_a.vertex_buffer().handle(), nullptr);
    EXPECT_EQ(mesh_a.index_buffer().handle(), nullptr);
    EXPECT_EQ(mesh_a.index_count(), 0U);

    EXPECT_EQ(original_vertex_buffer_handle, mesh_b.vertex_buffer().handle());
    EXPECT_EQ(original_index_buffer_handle, mesh_b.index_buffer().handle());
    EXPECT_EQ(original_index_count, mesh_b.index_count());
}

TEST_F(ValidatedVulkanMemory, MoveAssignsGPUMesh)
{
    auto mesh_a = cb::sandbox::upload_mesh(*_logical_device,
                                           *_allocator,
                                           cb::sandbox::make_plane());

    auto const original_vertex_buffer_handle = mesh_a.vertex_buffer().handle();
    auto const original_index_buffer_handle = mesh_a.index_buffer().handle();
    auto const original_index_count = mesh_a.index_count();

    auto mesh_b = cb::sandbox::upload_mesh(*_logical_device,
                                           *_allocator,
                                           cb::sandbox::make_cube());

    auto const before_move = allocation_count();

    mesh_b = std::move(mesh_a);

    EXPECT_EQ(allocation_count(), before_move - 2U);

    EXPECT_EQ(mesh_a.vertex_buffer().handle(), nullptr);
    EXPECT_EQ(mesh_a.index_buffer().handle(), nullptr);
    EXPECT_EQ(mesh_a.index_count(), 0U);

    EXPECT_EQ(original_vertex_buffer_handle, mesh_b.vertex_buffer().handle());
    EXPECT_EQ(original_index_buffer_handle, mesh_b.index_buffer().handle());
    EXPECT_EQ(original_index_count, mesh_b.index_count());
}

TEST_F(ValidatedVulkanMemory, SelfMoveAssignsGPUMesh)
{
    auto mesh_a = cb::sandbox::upload_mesh(*_logical_device,
                                           *_allocator,
                                           cb::sandbox::make_plane());

    auto const original_vertex_buffer_handle = mesh_a.vertex_buffer().handle();
    auto const original_index_buffer_handle = mesh_a.index_buffer().handle();
    auto const original_index_count = mesh_a.index_count();

    mesh_a.operator=(std::move(mesh_a));

    EXPECT_EQ(original_vertex_buffer_handle, mesh_a.vertex_buffer().handle());
    EXPECT_EQ(original_index_buffer_handle, mesh_a.index_buffer().handle());
    EXPECT_EQ(original_index_count, mesh_a.index_count());
}

TEST_F(ValidatedVulkanMemory, DrawsIndexed)
{
    vk::Extent2D constexpr extent { .width = 64U, .height = 64U };

    // --------------------------------------------------------------------------------------------
    // readback buffer and bytes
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
    // build the pipeline
    auto const pipeline = make_test_pipeline(*_logical_device,
                                              color_image.description().format,
                                              vk::Format::eUndefined,
                                              "03procedural_mesh.vert.spv",
                                              "03procedural_mesh.frag.spv",
                                              cb::sandbox::vertex_bindings,
                                              cb::sandbox::vertex_attributes,
                                              { }, { });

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

    EXPECT_EQ(pixel_at(8U, 13U), black);
    EXPECT_EQ(pixel_at(52U, 61U), black);

    auto const expect_pixel_near =
        [](Rgba8 const &actual, Rgba8 const &expected, int const tolerance = 2)
        {
            auto const [ar, ag, ab, aa] = actual;
            auto const [er, eg, eb, ea] = expected;

            EXPECT_NEAR(static_cast<int>(ar), static_cast<int>(er), tolerance);
            EXPECT_NEAR(static_cast<int>(ag), static_cast<int>(eg), tolerance);
            EXPECT_NEAR(static_cast<int>(ab), static_cast<int>(eb), tolerance);
            EXPECT_EQ(aa, ea);
        };

    expect_pixel_near(pixel_at(16U, 16U), Rgba8 { 188,   0, 3, 255 });
    expect_pixel_near(pixel_at(47U, 16U), Rgba8 {   3, 185, 3, 255 });std::swap(plane_cpu.vertices[0U], plane_cpu.vertices[1U]);

    expect_pixel_near(pixel_at(40U, 24U), Rgba8 { 45, 96, 51, 255 });
    expect_pixel_near(pixel_at(22U, 35U), Rgba8 { 101, 26, 65, 255 });

    write_bmp("indexed_quad.bmp", extent.width, extent.height, color_bytes);
}

} // namespace cb::vulkan
