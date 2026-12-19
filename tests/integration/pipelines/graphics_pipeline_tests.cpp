#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

#include <gtest/gtest.h>
#include <filesystem>

namespace cb::vulkan
{

TEST_F(ValidatedVulkanDevice, CreatesGraphicsPipeline)
{
    auto const shader_dir = std::filesystem::path { CB_TEST_SHADER_DIR };
    auto const vertex_code = load_spirv(shader_dir / "01triangle.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "01triangle.frag.spv");

    ShaderModule     const vertex   { *_logical_device, vertex_code };
    ShaderModule     const fragment { *_logical_device, fragment_code };
    PipelineLayout   const layout   { *_logical_device };
    GraphicsPipeline const pipeline {
        *_logical_device,
        {
            .layout = layout.handle(),
            .vertex_shader = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format = vk::Format::eR8G8B8A8Unorm,
        },
    };

    EXPECT_TRUE(pipeline.handle());
}

} // namespace cb::vulkan