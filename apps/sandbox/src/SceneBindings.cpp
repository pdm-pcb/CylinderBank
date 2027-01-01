#include "SceneBindings.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"

#include <vulkan/vulkan.hpp>

#include <span>
#include <stdexcept>

namespace cb::sandbox
{

// ================================================================================================
SceneBindings::SceneBindings(cb::vulkan::LogicalDevice const &logical_device,
                             cb::vulkan::MemoryAllocator const &allocator,
                             std::uint32_t const frames_in_flight)
{
    if(frames_in_flight == 0U)
    {
        throw std::invalid_argument { "Frames in flight must be greater than zero." };
    }

    _uniform_buffers.reserve(frames_in_flight);
    for(std::uint32_t i = 0; i != frames_in_flight; ++i)
    {
        _uniform_buffers.emplace_back(
            allocator,
            cb::vulkan::Buffer::Config {
                .size = sizeof(FrameUniforms),
                .usage = vk::BufferUsageFlagBits::eUniformBuffer,
                .access = cb::vulkan::MemoryAccess::Upload,
            });
    }



    auto const &native = logical_device.native();

    vk::DescriptorSetLayoutBinding const frame_binding {
        .binding = 0U,
        .descriptorType = vk::DescriptorType::eUniformBuffer,
        .descriptorCount = 1U,
        .stageFlags = vk::ShaderStageFlagBits::eVertex,
    };

    _set_layout = native.createDescriptorSetLayout({
        .bindingCount = 1U,
        .pBindings = &frame_binding,
    });

    vk::DescriptorPoolSize const size {
        .type = vk::DescriptorType::eUniformBuffer,
        .descriptorCount = frames_in_flight,

    };

    _descriptor_pool = native.createDescriptorPool({
        .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
        .maxSets = frames_in_flight,
        .poolSizeCount = 1U,
        .pPoolSizes = &size,
    });

    std::vector<vk::DescriptorSetLayout> layouts(frames_in_flight, *_set_layout);

    _descriptor_sets = vk::raii::DescriptorSets {
        native,
        vk::DescriptorSetAllocateInfo {
            .descriptorPool = *_descriptor_pool,
            .descriptorSetCount = frames_in_flight,
            .pSetLayouts = layouts.data(),
        },
    };

    for(std::uint32_t i = 0U; i != frames_in_flight; ++i)
    {
        vk::DescriptorBufferInfo const info {
            .buffer = _uniform_buffers[i].handle(),
            .offset = 0U,
            .range = sizeof(FrameUniforms),
        };

        vk::WriteDescriptorSet const write {
            .dstSet = *_descriptor_sets[i],
            .dstBinding = 0U,
            .descriptorCount = 1U,
            .descriptorType = vk::DescriptorType::eUniformBuffer,
            .pBufferInfo = &info,
        };

        native.updateDescriptorSets(write, { });
    }
}

// ================================================================================================
void SceneBindings::update_frame(std::uint32_t const slot, FrameUniforms const &uniforms) const
{
    _uniform_buffers.at(slot).write_from(std::as_bytes(std::span { &uniforms, 1U }));
}

} // namespace cb::sandbox