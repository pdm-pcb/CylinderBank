#ifndef CYLINDERBANK_VULKAN_PIPELINES_PIPELINELAYOUT_HPP
#define CYLINDERBANK_VULKAN_PIPELINES_PIPELINELAYOUT_HPP

#include <vulkan/vulkan_raii.hpp>

#include <span>

namespace cb::vulkan
{

class LogicalDevice;

class PipelineLayout final
{
public:
    PipelineLayout(LogicalDevice const &logical_device,
                   std::span<vk::DescriptorSetLayout const> descriptor_set_layouts,
                   std::span<vk::PushConstantRange const> push_constant_ranges);

    PipelineLayout(LogicalDevice const &&,
                   std::span<vk::DescriptorSetLayout const>,
                   std::span<vk::PushConstantRange const>) = delete;

    PipelineLayout() = delete;

    ~PipelineLayout() noexcept = default;

    PipelineLayout(PipelineLayout const &) = delete;
    PipelineLayout(PipelineLayout &&) noexcept = default;

    PipelineLayout & operator=(PipelineLayout const &) = delete;
    PipelineLayout & operator=(PipelineLayout &&) noexcept ;

    [[nodiscard]] auto handle() const noexcept
    {
        return *_native;
    }

private:
    vk::raii::PipelineLayout _native { nullptr };
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_PIPELINES_PIPELINELAYOUT_HPP