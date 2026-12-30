#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"

#include <array>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

// =================================================================================================
GraphicsPipeline::GraphicsPipeline(LogicalDevice const &device, Config const &config)
{
    if(!config.layout)
    {
        throw std::invalid_argument { "Graphics pipeline requires a pipeline layout." };
    }

    if(!config.vertex_shader)
    {
        throw std::invalid_argument { "Graphics pipeline requires a vertex shader." };
    }

    if(!config.fragment_shader)
    {
        throw std::invalid_argument { "Graphics pipeline requires a fragment shader." };
    }

    if(config.color_format == vk::Format::eUndefined)
    {
        throw std::invalid_argument { "Graphics pipeline requires a color attachment format." };
    }

    if(config.depth_test_enabled && config.depth_format == vk::Format::eUndefined)
    {
        throw std::invalid_argument {
            "Graphics pipeline cannot enable depth testing with no depth format."
        };
    }

    std::array const shader_stages {
        vk::PipelineShaderStageCreateInfo {
            .pNext { },
            .flags { },
            .stage = vk::ShaderStageFlagBits::eVertex,
            .module = config.vertex_shader,
            .pName = "main",
            .pSpecializationInfo { },
        },
        vk::PipelineShaderStageCreateInfo {
            .pNext { },
            .flags { },
            .stage = vk::ShaderStageFlagBits::eFragment,
            .module = config.fragment_shader,
            .pName = "main",
            .pSpecializationInfo { },
        },
    };

    vk::PipelineVertexInputStateCreateInfo const vertex_input {
        .pNext { },
        .flags { },
        .vertexBindingDescriptionCount =
            static_cast<std::uint32_t>(config.vertex_bindings.size()),
        .pVertexBindingDescriptions = config.vertex_bindings.data(),
        .vertexAttributeDescriptionCount =
            static_cast<std::uint32_t>(config.vertex_attributes.size()),
        .pVertexAttributeDescriptions = config.vertex_attributes.data(),
    };

    vk::PipelineInputAssemblyStateCreateInfo const input_assembly {
        .topology = vk::PrimitiveTopology::eTriangleList,
        .primitiveRestartEnable = vk::False,
    };

    vk::PipelineViewportStateCreateInfo const viewport_state {
        .viewportCount = 1U,
        .scissorCount = 1U,
    };

    std::array<vk::DynamicState, 2> constexpr dynamic_states {
        vk::DynamicState::eViewport,
        vk::DynamicState::eScissor,
    };

    vk::PipelineDynamicStateCreateInfo const dynamic_state {
        .dynamicStateCount = static_cast<std::uint32_t>(dynamic_states.size()),
        .pDynamicStates = dynamic_states.data(),
    };

    vk::PipelineRasterizationStateCreateInfo const rasterization {
        .depthClampEnable = vk::False,
        .rasterizerDiscardEnable = vk::False,
        .polygonMode = vk::PolygonMode::eFill,
        .cullMode = vk::CullModeFlagBits::eNone,
        .frontFace = vk::FrontFace::eCounterClockwise,
        .depthBiasEnable = vk::False,
        .lineWidth = 1.0f,
    };

    vk::PipelineMultisampleStateCreateInfo const multisampling {
        .rasterizationSamples = vk::SampleCountFlagBits::e1,
        .sampleShadingEnable = vk::False,
    };

    vk::PipelineColorBlendAttachmentState const blend_attachment {
        .blendEnable = vk::False,
        .colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
                          vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA,
    };

    vk::PipelineColorBlendStateCreateInfo const color_blending {
        .logicOpEnable = vk::False,
        .attachmentCount = 1U,
        .pAttachments = &blend_attachment,
    };

    vk::PipelineRenderingCreateInfo const rendering {
        .colorAttachmentCount = 1U,
        .pColorAttachmentFormats = &config.color_format,
        .depthAttachmentFormat = config.depth_format,
        .stencilAttachmentFormat = vk::Format::eUndefined,
    };

    vk::PipelineDepthStencilStateCreateInfo const depth_stencil {
        .depthTestEnable = config.depth_test_enabled,
        .depthWriteEnable = config.depth_test_enabled,
        .depthCompareOp = vk::CompareOp::eLess,
        .depthBoundsTestEnable = false,
        .stencilTestEnable = false,
    };

    vk::GraphicsPipelineCreateInfo const create_info {
        .pNext = &rendering,

        .stageCount = static_cast<std::uint32_t>(shader_stages.size()),
        .pStages = shader_stages.data(),

        .pVertexInputState = &vertex_input,
        .pInputAssemblyState = &input_assembly,
        .pViewportState = &viewport_state,
        .pRasterizationState = &rasterization,
        .pMultisampleState = &multisampling,
        .pDepthStencilState = &depth_stencil,
        .pColorBlendState = &color_blending,
        .pDynamicState = &dynamic_state,

        .layout = config.layout,
        .renderPass = nullptr,
    };

    _native = vk::raii::Pipeline {
        device.native(),
        nullptr,
        create_info,
    };
}

// =================================================================================================
GraphicsPipeline & GraphicsPipeline::operator=(GraphicsPipeline &&rhs) noexcept
{
    if(this != &rhs)
    {
        _native.clear();
        _native = std::exchange(rhs._native, nullptr);
    }

    return *this;
}

} // namespace cb::vulkan