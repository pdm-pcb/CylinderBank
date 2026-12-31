#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"

namespace cb::vulkan
{

// =================================================================================================
PipelineLayout::PipelineLayout(LogicalDevice const &logical_device,
                               std::span<vk::DescriptorSetLayout const> descriptor_set_layouts,
                               std::span<vk::PushConstantRange const> push_constant_ranges)
{
    auto const limits = logical_device.physical_device().native().getProperties().limits;

    if(descriptor_set_layouts.size() > limits.maxBoundDescriptorSets)
    {
        throw std::invalid_argument("Descriptor set count exceeds device limits.");
    }

    for(auto const layout : descriptor_set_layouts)
    {
        if(!layout)
        {
            throw std::invalid_argument("Descriptor set layout cannot be null.");
        }
    }

    vk::ShaderStageFlags used_push_constant_stages { };

    for(auto const range : push_constant_ranges)
    {
        if(range.size == 0U)
        {
            throw std::invalid_argument("Push constant range cannot have zero size.");
        }

        if(range.offset % 4U != 0U || range.size % 4U != 0U)
        {
            throw std::invalid_argument("Push constant range must be four-byte aligned.");
        }

        if(range.offset >= limits.maxPushConstantsSize ||
           range.size > limits.maxPushConstantsSize - range.offset)
        {
            throw std::invalid_argument("Push constant range exceeds device limits.");
        }

        if(!range.stageFlags)
        {
            throw std::invalid_argument("Push constant range requires shader stages.");
        }

        auto constexpr permitted_stages =
            vk::ShaderStageFlagBits::eVertex
            | vk::ShaderStageFlagBits::eFragment;

        if((range.stageFlags & permitted_stages) != range.stageFlags)
        {
            throw std::invalid_argument("Unsupported push constant shader stage.");
        }

        if(used_push_constant_stages & range.stageFlags)
        {
            throw std::invalid_argument("Duplicate push constant shader stage.");
        }

        used_push_constant_stages |= range.stageFlags;
    }

    vk::PipelineLayoutCreateInfo const create_info {
        .setLayoutCount = static_cast<uint32_t>(descriptor_set_layouts.size()),
        .pSetLayouts = descriptor_set_layouts.data(),
        .pushConstantRangeCount = static_cast<uint32_t>(push_constant_ranges.size()),
        .pPushConstantRanges = push_constant_ranges.data(),
    };

    _native = logical_device.native().createPipelineLayout(create_info);
}

// =================================================================================================
PipelineLayout &PipelineLayout::operator=(PipelineLayout &&rhs) noexcept
{
    if(this != &rhs)
    {
        _native.clear();
        _native = std::exchange(rhs._native, nullptr);
    }

    return *this;
}

} // namespace cb::vulkan