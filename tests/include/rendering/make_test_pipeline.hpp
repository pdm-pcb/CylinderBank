#ifndef CYLINDERBANK_MAKE_TEST_PIPELINE_HPP
#define CYLINDERBANK_MAKE_TEST_PIPELINE_HPP

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"

#include <filesystem>
#include <span>
#include <string_view>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan::test
{

[[nodiscard]] inline GraphicsPipeline
make_test_pipeline(LogicalDevice const &logical_device,
                   vk::Format const color_format,
                   vk::Format const depth_format,
                   std::string_view const vertex_shader_filename,
                   std::string_view const fragment_shader_filename,
                   std::span<vk::VertexInputBindingDescription const> const vertex_bindings,
                   std::span<vk::VertexInputAttributeDescription const> const vertex_attributes,
                   std::span<vk::DescriptorSetLayout const> const descriptor_set_layouts,
                   std::span<vk::PushConstantRange const> const push_constant_ranges)
{
    auto const shader_dir = std::filesystem::path { CB_COMPILED_SHADER_DIR };
    auto const vertex_code = load_spirv(shader_dir / vertex_shader_filename);
    auto const fragment_code = load_spirv(shader_dir / fragment_shader_filename);

    ShaderModule const vertex { logical_device, vertex_code };
    ShaderModule const fragment { logical_device, fragment_code };

    PipelineLayout const pipeline_layout {
        logical_device,
        descriptor_set_layouts,
        push_constant_ranges,
    };

    return {
        logical_device,
        {
            .layout = pipeline_layout.handle(),
            .vertex_shader = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format = color_format,
            .depth_test_enabled = depth_format != vk::Format::eUndefined,
            .depth_format = depth_format,
            .vertex_bindings = vertex_bindings,
            .vertex_attributes = vertex_attributes,
        },
    };
}

} // namespace cb::vulkan::test

#endif // CYLINDERBANK_MAKE_TEST_PIPELINE_HPP
