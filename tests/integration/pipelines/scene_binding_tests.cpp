#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "CylinderBank/vulkan/commands/record_and_wait.hpp"
#include "CylinderBank/vulkan/commands/submit_and_wait.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/ImageView.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"
#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"

#include "GPUMesh.hpp"
#include "MeshData.hpp"
#include "MeshVertexFormat.hpp"
#include "SceneBindings.hpp"

#include "fixtures/ValidatedVulkanMemory.hpp"
#include "render_helpers.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <span>
#include <string>

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

namespace
{

using cb::sandbox::DrawConstants;
using cb::sandbox::FrameUniforms;
using cb::sandbox::GPUMesh;
using cb::sandbox::SceneBindings;

constexpr vk::Extent2D extent {
    .width = 64U,
    .height = 64U,
};

constexpr auto color_format = vk::Format::eR8G8B8A8Unorm;

using Pixels = std::array<Rgba8, extent.width * extent.height>;

constexpr Rgba8 blue { 0U, 0U, 255U, 255U };

constexpr FrameUniforms white_uniform {
    .tint = { 1.0f, 1.0f, 1.0f, 1.0f },
};

constexpr FrameUniforms red_uniform {
    .tint = { 1.0f, 0.0f, 0.0f, 1.0f },
};

constexpr FrameUniforms green_uniform {
    .tint = { 0.0f, 1.0f, 0.0f, 1.0f },
};

constexpr FrameUniforms blue_uniform {
    .tint = { 0.0f, 0.0f, 1.0f, 1.0f },
};

constexpr DrawConstants centered_draw {
    .offset = { 0.0f, 0.0f, 0.0f, 0.0f },
    .tint = { 1.0f, 1.0f, 1.0f, 1.0f },
};

// ================================================================================================
// Geometry

[[nodiscard]]
cb::sandbox::MeshData make_white_quad()
{
    auto mesh = cb::sandbox::make_plane();

    for(auto &vertex : mesh.vertices)
    {
        vertex.position[0] *= 0.5f;
        vertex.position[1] *= 0.5f;

        vertex.color = { 1.0f, 1.0f, 1.0f };
    }

    return mesh;
}

// ================================================================================================
// Pipeline creation

[[nodiscard]]
PipelineLayout make_scene_layout(LogicalDevice const &device,
                                 vk::DescriptorSetLayout const set_layout)
{
    std::array const layouts { set_layout };

    std::array const ranges {
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eVertex,
            .offset = 0U,
            .size = sizeof(DrawConstants),
        },
    };

    return { device, layouts, ranges };
}

[[nodiscard]]
GraphicsPipeline make_scene_pipeline(LogicalDevice const &device, PipelineLayout const &layout)
{
    auto const shader_dir = std::filesystem::path { CB_COMPILED_SHADER_DIR };
    auto const vertex_code = load_spirv(shader_dir / "04scene.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "04scene.frag.spv");

    ShaderModule const vertex { device, vertex_code };
    ShaderModule const fragment { device, fragment_code };

    return {
        device,
        {
            .layout = layout.handle(),
            .vertex_shader = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format = color_format,
            .vertex_bindings = cb::sandbox::vertex_bindings,
            .vertex_attributes = cb::sandbox::vertex_attributes,
        },
    };
}

// ================================================================================================
// Scene resources

struct SceneResources final
{
    SceneResources(LogicalDevice const &device,
                   MemoryAllocator const &allocator,
                   std::uint32_t const slots)
        : bindings { device, allocator, slots },
          layout { make_scene_layout(device, bindings.set_layout()) },
          pipeline { make_scene_pipeline(device, layout) },
          mesh { cb::sandbox::upload_mesh(device, allocator, make_white_quad()) }
    {
    }

    SceneBindings bindings;
    PipelineLayout layout;
    GraphicsPipeline pipeline;
    GPUMesh mesh;
};

// ================================================================================================
// Offscreen resources

struct OffscreenTarget final
{
    OffscreenTarget(LogicalDevice const &device, MemoryAllocator const &allocator)
        : image {
              allocator,
              {
                  .extent = extent,
                  .format = color_format,
                  .usage = vk::ImageUsageFlagBits::eColorAttachment
                         | vk::ImageUsageFlagBits::eTransferSrc,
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
                  .size = extent.width * extent.height * sizeof(Rgba8),
                  .usage = vk::BufferUsageFlagBits::eTransferDst,
                  .access = MemoryAccess::Readback,
              },
          }
    {
    }

    [[nodiscard]]
    Pixels read_pixels() const
    {
        Pixels pixels { };

        readback.read_into(std::as_writable_bytes(std::span { pixels }));

        return pixels;
    }

    Image image;
    ImageView view;
    Buffer readback;
};

// ================================================================================================
// Pixel verification

void expect_pixel(Pixels const &pixels,
                  std::size_t const x,
                  std::size_t const y,
                  Rgba8 const &expected)
{
    auto const &actual = pixels.at(y * extent.width + x);

    EXPECT_EQ(actual, expected) << "Pixel (" << x << ", " << y << ")";

    if(actual != expected)
    {
        auto const name =
            std::string { ::testing::UnitTest::GetInstance()->current_test_info()->name() };

        write_bmp(name + "_failure.bmp", extent.width, extent.height, pixels);
    }
}

// ================================================================================================
// Command recording

void record_scene(vk::CommandBuffer const cmd,
                  SceneResources const &scene,
                  OffscreenTarget const &target,
                  std::size_t const slot,
                  std::span<DrawConstants const> const draws)
{
    auto const color_range =
        full_subresource_range(target.image.description(), vk::ImageAspectFlagBits::eColor);

    auto const pre_render =
        make_image_barrier(target.image.handle(),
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

    vk::RenderingAttachmentInfo const attachment {
        .imageView = target.view.handle(),
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue =
            vk::ClearValue {
                vk::ClearColorValue {
                    std::array { 0.0f, 0.0f, 0.0f, 1.0f },
                },
            },
    };

    vk::RenderingInfo const rendering {
        .renderArea = {
            .offset = { .x = 0, .y = 0 },
            .extent = extent,
        },
        .layerCount = 1U,
        .colorAttachmentCount = 1U,
        .pColorAttachments = &attachment,
    };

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

    cmd.beginRendering(rendering);

    cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, scene.pipeline.handle());

    cmd.setViewport(0U, viewport);
    cmd.setScissor(0U, scissor);

    cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics,
                           scene.layout.handle(),
                           0U,
                           scene.bindings.descriptor_set(slot),
                           { });

    cmd.bindVertexBuffers(0U, scene.mesh.vertex_buffer().handle(), vk::DeviceSize { 0U });

    cmd.bindIndexBuffer(scene.mesh.index_buffer().handle(), 0U, cb::sandbox::GPUMesh::index_type());

    for(auto const &draw : draws)
    {
        cmd.pushConstants<DrawConstants>(scene.layout.handle(),
                                         vk::ShaderStageFlagBits::eVertex,
                                         0U,
                                         draw);

        cmd.drawIndexed(scene.mesh.index_count(), 1U, 0U, 0, 0U);
    }

    cmd.endRendering();

    record_image_readback_barriers(cmd,
                                   target.image,
                                   target.readback,
                                   vk::ImageAspectFlagBits::eColor,
                                   {
                                       .layout = vk::ImageLayout::eColorAttachmentOptimal,
                                       .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                                       .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                                   });
}

void record_reusable_scene(vk::raii::CommandBuffer const &cmd,
                           SceneResources const &scene,
                           OffscreenTarget const &target,
                           std::size_t const slot,
                           std::span<DrawConstants const> const draws)
{
    cmd.begin(vk::CommandBufferBeginInfo { });

    record_scene(*cmd, scene, target, slot, draws);

    cmd.end();
}

} // namespace

// ================================================================================================
// Integration tests

TEST_F(ValidatedVulkanMemory, RejectsOutOfRangeFrameSlot)
{
    SceneBindings const bindings {
        *_logical_device,
        *_allocator,
        2U,
    };

    EXPECT_THROW(bindings.update_frame(2U, white_uniform),
                 std::out_of_range);

    EXPECT_THROW(static_cast<void>(bindings.descriptor_set(2U)),
                 std::out_of_range);

    EXPECT_THROW(static_cast<void>(bindings.uniform_buffer_handle(2U)),
                 std::out_of_range);
}

TEST_F(ValidatedVulkanMemory, RejectsZeroFrameSlots)
{
    auto const baseline = allocation_count();

    EXPECT_THROW(
        static_cast<void>(SceneBindings {
            *_logical_device,
            *_allocator,
            0U,
        }),
        std::invalid_argument);

    EXPECT_EQ(allocation_count(), baseline);
}

TEST_F(ValidatedVulkanMemory, AllocatesEachSlotItsOwnSetAndBuffer)
{
    std::array constexpr slot_counts { 1U, 2U, 3U };

    for(auto const count : slot_counts)
    {
        SCOPED_TRACE(count);

        auto const baseline = allocation_count();

        {
            SceneBindings const bindings { *_logical_device, *_allocator, count };

            ASSERT_TRUE(bindings.set_layout());

            EXPECT_EQ(allocation_count(), baseline + count);

            for(std::size_t i = 0U; i < count; ++i)
            {
                ASSERT_TRUE(bindings.descriptor_set(i));
                ASSERT_TRUE(bindings.uniform_buffer_handle(i));

                for(std::size_t j = 0U; j < i; ++j)
                {
                    EXPECT_NE(bindings.descriptor_set(i), bindings.descriptor_set(j));
                    EXPECT_NE(bindings.uniform_buffer_handle(i), bindings.uniform_buffer_handle(j));
                }
            }
        }

        EXPECT_EQ(allocation_count(), baseline);
    }
}

// ================================================================================================

TEST_F(ValidatedVulkanMemory, UniformChangesPixelWithoutDescriptorRewrite)
{
    SceneResources  const scene  { *_logical_device, *_allocator, 1U };
    OffscreenTarget const target { *_logical_device, *_allocator };

    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index(),
    };

    auto const buffers = pool.allocate_primary_buffers();
    auto const &cmd = buffers.front();

    std::array constexpr draws { centered_draw };

    auto const original_set = scene.bindings.descriptor_set(0U);

    auto const original_buffer = scene.bindings.uniform_buffer_handle(0U);

    // First submission: red.
    scene.bindings.update_frame(0U, red_uniform);

    record_reusable_scene(cmd, scene, target, 0U, draws);

    ASSERT_EQ(submit_and_wait(*_logical_device, cmd), vk::Result::eSuccess);

    auto const first = target.read_pixels();

    expect_pixel(first, 32U, 29U, red);
    expect_pixel(first, 4U, 29U, black);

    // Change only the buffer contents.
    scene.bindings.update_frame(0U, green_uniform);

    EXPECT_EQ(scene.bindings.descriptor_set(0U), original_set);
    EXPECT_EQ(scene.bindings.uniform_buffer_handle(0U), original_buffer);

    // Submit the same recorded command buffer.
    ASSERT_EQ(submit_and_wait(*_logical_device, cmd), vk::Result::eSuccess);

    auto const second = target.read_pixels();

    expect_pixel(second, 32U, 29U, green);
    expect_pixel(second, 4U, 29U, black);
}

// ================================================================================================

TEST_F(ValidatedVulkanMemory, PushConstantsChangeDrawPositionAndColor)
{
    SceneResources  const scene  { *_logical_device, *_allocator, 1U };
    OffscreenTarget const target { *_logical_device, *_allocator };

    scene.bindings.update_frame(0U, white_uniform);

    std::array constexpr draws {
        DrawConstants {
            .offset = { -0.5f, 0.0f, 0.0f, 0.0f },
            .tint = { 1.0f, 0.0f, 0.0f, 1.0f },
        },
        DrawConstants {
            .offset = { 0.5f, 0.0f, 0.0f, 0.0f },
            .tint = { 0.0f, 1.0f, 0.0f, 1.0f },
        },
    };

    record_and_wait(*_logical_device,
                    [&](vk::CommandBuffer const cmd)
                    { record_scene(cmd, scene, target, 0U, draws); });

    auto const pixels = target.read_pixels();

    expect_pixel(pixels, 4U, 29U, black);
    expect_pixel(pixels, 16U, 29U, red);
    expect_pixel(pixels, 32U, 29U, black);
    expect_pixel(pixels, 48U, 29U, green);
    expect_pixel(pixels, 60U, 29U, black);
}

// ================================================================================================

TEST_F(ValidatedVulkanMemory, TwoSubmittedSlotsHaveIndependentUniforms)
{
    SceneResources  const scene    { *_logical_device, *_allocator, 2U };
    OffscreenTarget const target_a { *_logical_device, *_allocator };
    OffscreenTarget const target_b { *_logical_device, *_allocator };

    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index(),
    };

    auto const buffers = pool.allocate_primary_buffers(2U);
    auto const &cmd_a = buffers[0U];
    auto const &cmd_b = buffers[1U];

    auto const &device = _logical_device->native();
    auto const &queue = _logical_device->graphics_queue();

    vk::raii::Fence const fence_a {
        device,
        vk::FenceCreateInfo { },
    };

    vk::raii::Fence const fence_b {
        device,
        vk::FenceCreateInfo { },
    };

    // Record both command buffers with their respective sets.
    std::array constexpr draws { centered_draw };

    scene.bindings.update_frame(0U, red_uniform);

    record_reusable_scene(cmd_a, scene, target_a, 0U, draws);

    record_reusable_scene(cmd_b, scene, target_b, 1U, draws);

    auto const submit = [&queue](vk::CommandBuffer const cmd, vk::Fence const fence)
    {
        vk::CommandBufferSubmitInfo const cmd_info {
            .commandBuffer = cmd,
            .deviceMask = 1U,
        };

        vk::SubmitInfo2 const submit_info {
            .commandBufferInfoCount = 1U,
            .pCommandBufferInfos = &cmd_info,
        };

        queue.submit2(submit_info, fence);
    };

    // Match the failure-handling policy of submit_and_wait().
    auto const drain_or_terminate = [&queue]()
    {
        try
        {
            queue.waitIdle();
        }
        catch(vk::DeviceLostError const &)
        {
            throw;
        }
        catch(...)
        {
            std::terminate();
        }
    };

    vk::Result result { };

    try
    {
        // Submit slot 0 without waiting.
        submit(*cmd_a, *fence_a);

        // Slot 1 must be independently writable.
        scene.bindings.update_frame(1U, green_uniform);

        submit(*cmd_b, *fence_b);

        std::array const fences {
            *fence_a,
            *fence_b,
        };

        constexpr std::uint64_t timeout = 5'000'000'000ULL;

        result = device.waitForFences(fences, vk::True, timeout);
    }
    catch(vk::DeviceLostError const &)
    {
        throw;
    }
    catch(...)
    {
        drain_or_terminate();
        throw;
    }

    if(result != vk::Result::eSuccess)
    {
        drain_or_terminate();
    }

    ASSERT_EQ(result, vk::Result::eSuccess);

    auto const first_a = target_a.read_pixels();
    auto const first_b = target_b.read_pixels();

    expect_pixel(first_a, 32U, 29U, red);
    expect_pixel(first_b, 32U, 29U, green);

    expect_pixel(first_a, 4U, 29U, black);
    expect_pixel(first_b, 4U, 29U, black);

    // Recycle slot 0 with a different uniform value.
    scene.bindings.update_frame(0U, blue_uniform);

    ASSERT_EQ(submit_and_wait(*_logical_device, cmd_a), vk::Result::eSuccess);

    // Render slot 1 again WITHOUT updating its uniform.
    ASSERT_EQ(submit_and_wait(*_logical_device, cmd_b), vk::Result::eSuccess);

    auto const second_a = target_a.read_pixels();
    auto const second_b = target_b.read_pixels();

    expect_pixel(second_a, 32U, 29U, blue);
    expect_pixel(second_b, 32U, 29U, green);
}

} // namespace cb::vulkan