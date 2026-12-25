#ifndef CYLINDERBANK_MAKE_TRIANGLE_PIPELINE_HPP
#define CYLINDERBANK_MAKE_TRIANGLE_PIPELINE_HPP

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"

#include <filesystem>

namespace cb::vulkan
{

[[nodiscard]] inline
GraphicsPipeline make_triangle_pipeline(LogicalDevice const &device,
                                        PipelineLayout const &layout,
                                        vk::Format const color_format)
{
    auto const shader_dir = std::filesystem::path { CB_TRIANGLE_SHADER_DIR };

    auto const vertex_code   = load_spirv(shader_dir / "01triangle.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "01triangle.frag.spv");

    ShaderModule const vertex   { device, vertex_code };
    ShaderModule const fragment { device, fragment_code };

    return GraphicsPipeline {
        device,
        {
            .layout          = layout.handle(),
            .vertex_shader   = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format    = color_format,
        },
    };
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_MAKE_TRIANGLE_PIPELINE_HPP