#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

#include <gtest/gtest.h>
#include <filesystem>

namespace cb::vulkan
{

static_assert(!std::is_default_constructible_v<GraphicsPipeline>);
static_assert(!std::is_copy_constructible_v<GraphicsPipeline>);
static_assert(!std::is_copy_assignable_v<GraphicsPipeline>);
static_assert(std::is_nothrow_move_constructible_v<GraphicsPipeline>);
static_assert(std::is_nothrow_move_assignable_v<GraphicsPipeline>);
static_assert(std::is_nothrow_destructible_v<GraphicsPipeline>);

static_assert(std::is_constructible_v<GraphicsPipeline, LogicalDevice const &,
                                      GraphicsPipeline::Config const &>);

static_assert(std::is_constructible_v<GraphicsPipeline, LogicalDevice &,
                                      GraphicsPipeline::Config const &>);

// Reject temporary logical devices
static_assert(!std::is_constructible_v<GraphicsPipeline, LogicalDevice &&,
                                       GraphicsPipeline::Config const &>);

static_assert(!std::is_constructible_v<GraphicsPipeline, LogicalDevice const &&,
                                       GraphicsPipeline::Config const &>);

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