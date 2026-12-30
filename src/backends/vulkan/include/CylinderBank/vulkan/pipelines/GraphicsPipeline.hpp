#ifndef CYLINDERBANK_VULKAN_PIPELINES_GRAPHICSPIPELINE_HPP
#define CYLINDERBANK_VULKAN_PIPELINES_GRAPHICSPIPELINE_HPP

#include <span>

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

class LogicalDevice;

class GraphicsPipeline final
{
  public:
    struct Config final
    {
        vk::PipelineLayout layout          { };
        vk::ShaderModule   vertex_shader   { };
        vk::ShaderModule   fragment_shader { };
        vk::Format         color_format    { vk::Format::eUndefined };

        bool depth_test_enabled { false };
        vk::Format depth_format { vk::Format::eUndefined };

        std::span<vk::VertexInputBindingDescription const> vertex_bindings { };
        std::span<vk::VertexInputAttributeDescription const> vertex_attributes { };
    };

    GraphicsPipeline(LogicalDevice const &device, Config const &config);
    GraphicsPipeline(LogicalDevice const &&, Config const &) = delete;
    GraphicsPipeline() = delete;

    ~GraphicsPipeline() noexcept = default;

    GraphicsPipeline(GraphicsPipeline const &) = delete;
    GraphicsPipeline(GraphicsPipeline &&rhs) noexcept = default;

    GraphicsPipeline & operator=(GraphicsPipeline const &) = delete;
    GraphicsPipeline & operator=(GraphicsPipeline &&rhs) noexcept;

    [[nodiscard]] auto handle() const noexcept
    {
        return *_native;
    }

  private:
    vk::raii::Pipeline _native { nullptr };
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_PIPELINES_GRAPHICSPIPELINE_HPP