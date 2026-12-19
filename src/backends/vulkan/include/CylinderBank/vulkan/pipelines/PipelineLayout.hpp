#ifndef CYLINDERBANK_VULKAN_PIPELINES_PIPELINELAYOUT_HPP
#define CYLINDERBANK_VULKAN_PIPELINES_PIPELINELAYOUT_HPP

#include <vulkan/vulkan_raii.hpp>
#include <cstdint>
#include <span>

namespace cb::vulkan
{

class LogicalDevice;

class PipelineLayout
{
public:
    explicit PipelineLayout(LogicalDevice const &device);
    explicit PipelineLayout(LogicalDevice const &&) = delete;
    PipelineLayout() = delete;

    ~PipelineLayout() noexcept = default;

    PipelineLayout(PipelineLayout const &) = delete;
    PipelineLayout(PipelineLayout &&) noexcept = default;

    PipelineLayout & operator=(PipelineLayout const &) = delete;
    PipelineLayout & operator=(PipelineLayout &&) noexcept ;

    [[nodiscard]] auto handle() const
    {
        return *_native;
    }

private:
    vk::raii::PipelineLayout _native { nullptr };
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_PIPELINES_PIPELINELAYOUT_HPP