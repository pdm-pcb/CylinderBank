#ifndef CB_SANDBOX_SCENERENDERER_HPP
#define CB_SANDBOX_SCENERENDERER_HPP

#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "GPUMesh.hpp"
#include "SceneBindings.hpp"

#include <cstdint>
#include <optional>
#include <vector>

#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

class LogicalDevice;
class DepthTarget;

} // namespace cb::vulkan

namespace cb::sandbox
{

struct SceneShaders
{
    std::vector<std::uint32_t> vertex;
    std::vector<std::uint32_t> fragment;
};

[[nodiscard]] SceneShaders load_scene_shaders();

// One renderer per logical device. A new surface generation may recreate the
// device; CPU-side shader data survives in the application scope.
class SceneRenderer final
{
public:
    SceneRenderer(cb::vulkan::LogicalDevice const &logical_device,
                  cb::vulkan::MemoryAllocator const &allocator,
                  std::uint32_t frames_in_flight);

    SceneRenderer(cb::vulkan::LogicalDevice const &&,
                  cb::vulkan::MemoryAllocator const &,
                  std::uint32_t) = delete;

    SceneRenderer(cb::vulkan::LogicalDevice const &,
                  cb::vulkan::MemoryAllocator const &&,
                  std::uint32_t) = delete;

    SceneRenderer(SceneRenderer const &) = delete;
    SceneRenderer(SceneRenderer &&) = delete;
    SceneRenderer &operator=(SceneRenderer const &) = delete;
    SceneRenderer &operator=(SceneRenderer &&) = delete;

    // Only at a swapchain boundary, after the old generation has drained.
    void prepare_swapchain(vk::SurfaceFormatKHR color_format,
                           vk::Format depth_format,
                           SceneShaders const &shaders);

    // Called inside present_frame's command recording scope.
    void record(vk::CommandBuffer cmd,
                vk::ImageView view,
                vk::Extent2D extent,
                std::uint32_t slot,
                cb::vulkan::DepthTarget const &depth_target) const;

private:
    cb::vulkan::LogicalDevice const &_device;
    SceneBindings _bindings;
    cb::vulkan::PipelineLayout _layout;
    std::optional<cb::vulkan::GraphicsPipeline> _pipeline;
    vk::SurfaceFormatKHR _color_format { };
    vk::Format _depth_format { vk::Format::eUndefined };
    GPUMesh _mesh;
};

} // namespace cb::sandbox

#endif // CB_SANDBOX_SCENERENDERER_HPP
