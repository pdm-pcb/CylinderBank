#ifndef CB_SANDBOX_SMOKETEST_HPP
#define CB_SANDBOX_SMOKETEST_HPP

#include "CylinderBank/vulkan/presentation/PresentationFrame.hpp"

#include <SDL3/SDL_video.h>
#include <vulkan/vulkan_raii.hpp>

#include <cstddef>
#include <optional>
#include <span>

namespace cb::vulkan
{

struct RequestedExtensions;
class Instance;
class PhysicalDevice;
class LogicalDevice;
class Swapchain;
class DepthTarget;

} // namespace cb::vulkan

namespace cb::sandbox
{
class SceneRenderer;

// Desktop WSI regression checks; the caller owns all resources and drains
// submitted commands before allowing any generation to unwind.
void run_smoke_test(::SDL_Window &window,
                    cb::vulkan::RequestedExtensions const &required_extensions,
                    cb::vulkan::Instance const &instance,
                    vk::raii::SurfaceKHR const &surface,
                    cb::vulkan::PhysicalDevice const &physical_device,
                    cb::vulkan::LogicalDevice const &logical_device,
                    cb::vulkan::Swapchain const &swapchain,
                    std::span<cb::vulkan::PresentationFrame> frames,
                    std::span<std::optional<cb::vulkan::DepthTarget>> depth_targets,
                    std::size_t &presented_count,
                    SceneRenderer const &renderer);

[[nodiscard]] std::optional<vk::Extent2D> wait_smoke_extent(SDL_Window &window);

} // namespace cb::sandbox

#endif // CB_SANDBOX_SMOKETEST_HPP
