#ifndef CYLINDERBANK_MAKE_TRIANGLE_PIPELINE_HPP
#define CYLINDERBANK_MAKE_TRIANGLE_PIPELINE_HPP

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"

#include <filesystem>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

[[nodiscard]] inline
GraphicsPipeline make_triangle_pipeline(LogicalDevice const &logical_device,
                                        vk::Format const color_format)
{
    auto const shader_dir = std::filesystem::path { CB_COMPILED_SHADER_DIR };
    auto const vertex_code   = load_spirv(shader_dir / "01triangle.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "01triangle.frag.spv");

    ShaderModule const vertex   { logical_device, vertex_code };
    ShaderModule const fragment { logical_device, fragment_code };

    PipelineLayout const layout { logical_device, { }, { } };

    return GraphicsPipeline {
        logical_device,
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