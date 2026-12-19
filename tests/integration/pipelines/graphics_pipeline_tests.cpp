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

    PipelineLayout const layout   { *_logical_device };
    ShaderModule   const vertex   { *_logical_device, vertex_code };
    ShaderModule   const fragment { *_logical_device, fragment_code };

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

TEST_F(ValidatedVulkanDevice, MoveConstructsGraphicsPipeline)
{
    auto const shader_dir = std::filesystem::path { CB_TEST_SHADER_DIR };
    auto const vertex_code = load_spirv(shader_dir / "01triangle.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "01triangle.frag.spv");

    PipelineLayout const layout   { *_logical_device };
    ShaderModule   const vertex   { *_logical_device, vertex_code };
    ShaderModule   const fragment { *_logical_device, fragment_code };

    GraphicsPipeline pipeline_a {
        *_logical_device,
        {
            .layout = layout.handle(),
            .vertex_shader = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format = vk::Format::eR8G8B8A8Unorm,
        },
    };

    ASSERT_TRUE(pipeline_a.handle());
    auto const handle_a = pipeline_a.handle();

    GraphicsPipeline const pipeline_b { std::move(pipeline_a) };
    ASSERT_TRUE(pipeline_b.handle());

    EXPECT_EQ(pipeline_b.handle(), handle_a);
    EXPECT_FALSE(pipeline_a.handle());
}

TEST_F(ValidatedVulkanDevice, MoveAssignsGraphicsPipeline)
{
    auto const shader_dir = std::filesystem::path { CB_TEST_SHADER_DIR };
    auto const vertex_code = load_spirv(shader_dir / "01triangle.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "01triangle.frag.spv");

    PipelineLayout const layout   { *_logical_device };
    ShaderModule   const vertex   { *_logical_device, vertex_code };
    ShaderModule   const fragment { *_logical_device, fragment_code };

    GraphicsPipeline pipeline_a {
        *_logical_device,
        {
            .layout = layout.handle(),
            .vertex_shader = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format = vk::Format::eR8G8B8A8Unorm,
        },
    };

    ASSERT_TRUE(pipeline_a.handle());
    auto const handle_a = pipeline_a.handle();

    GraphicsPipeline pipeline_b {
        *_logical_device,
        {
            .layout = layout.handle(),
            .vertex_shader = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format = vk::Format::eR8G8B8A8Unorm,
        },
    };

    ASSERT_TRUE(pipeline_b.handle());
    ASSERT_NE(pipeline_a.handle(), pipeline_b.handle());

    pipeline_b.operator=(std::move(pipeline_a));

    EXPECT_EQ(pipeline_b.handle(), handle_a);
    EXPECT_FALSE(pipeline_a.handle());
}

TEST_F(ValidatedVulkanDevice, SelfMoveAssignsGraphicsPipeline)
{
    auto const shader_dir = std::filesystem::path { CB_TEST_SHADER_DIR };
    auto const vertex_code = load_spirv(shader_dir / "01triangle.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "01triangle.frag.spv");

    PipelineLayout const layout   { *_logical_device };
    ShaderModule   const vertex   { *_logical_device, vertex_code };
    ShaderModule   const fragment { *_logical_device, fragment_code };

    GraphicsPipeline pipeline {
        *_logical_device,
        {
            .layout = layout.handle(),
            .vertex_shader = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format = vk::Format::eR8G8B8A8Unorm,
        },
    };

    ASSERT_TRUE(pipeline.handle());

    auto const original_handle = pipeline.handle();

    pipeline.operator=(std::move(pipeline));

    EXPECT_EQ(pipeline.handle(), original_handle);
}

TEST_F(ValidatedVulkanDevice, RejectsMissingPipelineLayout)
{
    auto const shader_dir = std::filesystem::path { CB_TEST_SHADER_DIR };
    auto const vertex_code = load_spirv(shader_dir / "01triangle.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "01triangle.frag.spv");

    ShaderModule   const vertex   { *_logical_device, vertex_code };
    ShaderModule   const fragment { *_logical_device, fragment_code };

    GraphicsPipeline::Config const config {
        .layout = nullptr,
        .vertex_shader = vertex.handle(),
        .fragment_shader = fragment.handle(),
        .color_format = vk::Format::eR8G8B8A8Unorm,
    };

    EXPECT_THROW((GraphicsPipeline { *_logical_device, config }), std::invalid_argument);
}

TEST_F(ValidatedVulkanDevice, RejectsMissingVertexShader)
{
    auto const shader_dir = std::filesystem::path { CB_TEST_SHADER_DIR };
    auto const vertex_code = load_spirv(shader_dir / "01triangle.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "01triangle.frag.spv");

    PipelineLayout const layout   { *_logical_device };
    ShaderModule   const fragment { *_logical_device, fragment_code };

    GraphicsPipeline::Config const config {
        .layout = layout.handle(),
        .vertex_shader = nullptr,
        .fragment_shader = fragment.handle(),
        .color_format = vk::Format::eR8G8B8A8Unorm,
    };

    EXPECT_THROW((GraphicsPipeline { *_logical_device, config }), std::invalid_argument);
}

TEST_F(ValidatedVulkanDevice, RejectsMissingFragmentShader)
{
    auto const shader_dir = std::filesystem::path { CB_TEST_SHADER_DIR };
    auto const vertex_code = load_spirv(shader_dir / "01triangle.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "01triangle.frag.spv");

    PipelineLayout const layout   { *_logical_device };
    ShaderModule   const vertex   { *_logical_device, vertex_code };

    GraphicsPipeline::Config const config {
        .layout = layout.handle(),
        .vertex_shader = vertex.handle(),
        .fragment_shader = nullptr,
        .color_format = vk::Format::eR8G8B8A8Unorm,
    };

    EXPECT_THROW((GraphicsPipeline { *_logical_device, config }), std::invalid_argument);
}

TEST_F(ValidatedVulkanDevice, RejectsUndefinedColorFormat)
{
    auto const shader_dir = std::filesystem::path { CB_TEST_SHADER_DIR };
    auto const vertex_code = load_spirv(shader_dir / "01triangle.vert.spv");
    auto const fragment_code = load_spirv(shader_dir / "01triangle.frag.spv");

    PipelineLayout const layout   { *_logical_device };
    ShaderModule   const vertex   { *_logical_device, vertex_code };
    ShaderModule   const fragment { *_logical_device, fragment_code };

    GraphicsPipeline::Config const config {
        .layout = layout.handle(),
        .vertex_shader = vertex.handle(),
        .fragment_shader = fragment.handle(),
        .color_format = vk::Format::eUndefined,
    };

    EXPECT_THROW((GraphicsPipeline { *_logical_device, config }), std::invalid_argument);
}

} // namespace cb::vulkan