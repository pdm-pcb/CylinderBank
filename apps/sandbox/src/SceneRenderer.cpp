#include "SceneRenderer.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"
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
        .vertex = load_shader_asset("shaders/01triangle.vert.spv"),
        .fragment = load_shader_asset("shaders/01triangle.frag.spv"),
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

}

// ================================================================================================
SceneRenderer::SceneRenderer(cb::vulkan::LogicalDevice const &logical_device,
                             cb::vulkan::MemoryAllocator const &allocator,
                             std::uint32_t const frames_in_flight) :
    _device { logical_device },
    _bindings { logical_device, allocator, frames_in_flight },
    _layout { make_scene_layout(logical_device, _bindings.set_layout()) }
{
}

// ================================================================================================
void SceneRenderer::prepare_swapchain(vk::SurfaceFormatKHR const format,
                                      SceneShaders const &shaders)
{
    if(_pipeline && _format == format)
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
            .color_format = format.format,
        },
    };
    _format = format;
}

// ================================================================================================
void SceneRenderer::record(vk::CommandBuffer const cmd,
                           vk::ImageView const view,
                           vk::Extent2D const extent) const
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

    vk::RenderingInfo const rendering_info {
        .renderArea = {
            .offset = { .x = 0, .y = 0 },
            .extent = extent,
        },
        .layerCount = 1U,
        .colorAttachmentCount = 1U,
        .pColorAttachments = &color_attachment,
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

    cmd.beginRendering(rendering_info);
    cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, _pipeline->handle());
    cmd.setViewport(0U, viewport);
    cmd.setScissor(0U, scissor);
    cmd.draw(3U, 1U, 0U, 0U);
    cmd.endRendering();
}

} // namespace cb::sandbox
