#include "SceneRenderer.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/images/DepthTarget.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"
#include "MeshData.hpp"
#include "MeshVertexFormat.hpp"
#include "ShaderAssets.hpp"

#include <array>
#include <stdexcept>
#include <vulkan/vulkan.hpp>

namespace cb::sandbox
{

// ================================================================================================
SceneShaders load_scene_shaders()
{
    return {
        .vertex = load_shader_asset("shaders/04scene.vert.spv"),
        .fragment = load_shader_asset("shaders/04scene.frag.spv"),
    };
}

// ================================================================================================
namespace
{

[[nodiscard]]
cb::vulkan::PipelineLayout make_scene_layout(cb::vulkan::LogicalDevice const &logical_device,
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

    return { logical_device, layouts, ranges };
}

// ================================================================================================
[[nodiscard]]
MeshData make_reference_quad()
{
    auto mesh = make_plane();

    for(auto &vertex : mesh.vertices)
    {
        vertex.position[2] = 0.0f;
        vertex.color = { 1.0f, 1.0f, 1.0f };
    }

    return mesh;
}

}

// ================================================================================================
SceneRenderer::SceneRenderer(cb::vulkan::LogicalDevice const &logical_device,
                             cb::vulkan::MemoryAllocator const &allocator,
                             std::uint32_t const frames_in_flight) :
    _device { logical_device },
    _bindings { logical_device, allocator, frames_in_flight },
    _layout { make_scene_layout(logical_device, _bindings.set_layout()) },
    _mesh { upload_mesh(logical_device, allocator, make_reference_quad()) }
{
}

// ================================================================================================
void SceneRenderer::prepare_swapchain(vk::SurfaceFormatKHR const color_format,
                                      vk::Format const depth_format,
                                      SceneShaders const &shaders)
{
    if(_pipeline && _color_format == color_format)
    {
        return;
    }

    cb::vulkan::ShaderModule const vertex { _device, shaders.vertex };
    cb::vulkan::ShaderModule const fragment { _device, shaders.fragment };

    _pipeline = cb::vulkan::GraphicsPipeline {
        _device,
        {
            .layout = _layout.handle(),
            .vertex_shader = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format = color_format.format,
            .depth_test_enabled = true,
            .depth_format = depth_format,
            .vertex_bindings = cb::sandbox::vertex_bindings,
            .vertex_attributes = cb::sandbox::vertex_attributes,
        },
    };
    _color_format = color_format;
}

// ================================================================================================
void SceneRenderer::record(vk::CommandBuffer const cmd,
                           vk::ImageView const view,
                           vk::Extent2D const extent,
                           std::size_t const slot,
                           cb::vulkan::DepthTarget const &depth_target) const
{
    if(!_pipeline)
    {
        throw std::logic_error { "Scene renderer has no prepared pipeline." };
    }

    vk::RenderingAttachmentInfo const color_attachment {
        .imageView = view,
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue =
            vk::ClearValue {
                vk::ClearColorValue { std::array { 0.0f, 0.0f, 0.0f, 1.0f } },
            },
    };

    vk::RenderingAttachmentInfo const depth_attachment {
        .imageView = depth_target.view_handle(),
        .imageLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eDontCare,
        .clearValue = vk::ClearValue {
            vk::ClearDepthStencilValue {
                .depth = 1.0f,
                .stencil = 0U,
            },
        },
    };

    vk::RenderingInfo const rendering_info {
        .renderArea = {
            .offset = { .x = 0, .y = 0 },
            .extent = extent,
        },
        .layerCount = 1U,
        .colorAttachmentCount = 1U,
        .pColorAttachments = &color_attachment,
        .pDepthAttachment = &depth_attachment,
    };

    vk::Viewport const viewport {
        .x = 0.0f,
        .y = static_cast<float>(extent.height),
        .width = static_cast<float>(extent.width),
        .height = -static_cast<float>(extent.height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };

    vk::Rect2D const scissor {
        .offset = { .x = 0, .y = 0 },
        .extent = extent,
    };

    FrameUniforms constexpr uniforms {
        .tint = { 1.0f, 1.0f, 1.0f, 1.0f },
    };

    std::array constexpr draws {
        DrawConstants {
            .offset = { -0.25f, 0.0f, 0.75f, 0.0f },
            .tint = { 1.0f, 0.0f, 0.0f, 1.0f },
        },
        DrawConstants {
            .offset = { 0.25f, 0.0f, 0.25f, 0.0f },
            .tint = { 0.0f, 1.0f, 0.0f, 1.0f },
        },
    };

    _bindings.update_frame(slot, uniforms);

    cb::vulkan::record_depth_barrier_for_clear(cmd, depth_target);

    cmd.beginRendering(rendering_info);

        cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, _pipeline->handle());

        cmd.setViewport(0U, viewport);
        cmd.setScissor(0U, scissor);

        cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics,
                               _layout.handle(),
                               0U,
                               _bindings.descriptor_set(slot),
                               {});

        cmd.bindVertexBuffers(0U,
                              _mesh.vertex_buffer().handle(),
                              vk::DeviceSize { 0U });

        cmd.bindIndexBuffer(_mesh.index_buffer().handle(),
                            0U,
                            GPUMesh::index_type());

        for(auto const &draw : draws)
        {
            cmd.pushConstants<DrawConstants>(_layout.handle(),
                                             vk::ShaderStageFlagBits::eVertex,
                                             0U,
                                             draw);

            cmd.drawIndexed(_mesh.index_count(), 1U, 0U, 0, 0U);
        }

    cmd.endRendering();
}

} // namespace cb::sandbox
