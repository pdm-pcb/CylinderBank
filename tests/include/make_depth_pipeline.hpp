#ifndef CYLINDERBANK_MAKE_DEPTH_PIPELINE_HPP
#define CYLINDERBANK_MAKE_DEPTH_PIPELINE_HPP

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"

#include <filesystem>

namespace cb::vulkan
{

[[nodiscard]] inline
GraphicsPipeline make_depth_pipeline(LogicalDevice const &logical_device,
                                     vk::Format const color_format,
                                     vk::Format const depth_format)
{
    auto const shader_dir = std::filesystem::path { CB_TRIANGLE_SHADER_DIR };
    auto const vertex_code   = load_spirv(shader_dir / "02depth_test.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "02depth_test.frag.spv");

    ShaderModule const vertex { logical_device, vertex_code };
    ShaderModule const fragment { logical_device, fragment_code };

    PipelineLayout const pipeline_layout { logical_device };

    return {
        logical_device,
        {
            .layout = pipeline_layout.handle(),
            .vertex_shader = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format = color_format,
            .depth_test_enabled = depth_format != vk::Format::eUndefined,
            .depth_format = depth_format,
        },
    };
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_MAKE_DEPTH_PIPELINE_HPP