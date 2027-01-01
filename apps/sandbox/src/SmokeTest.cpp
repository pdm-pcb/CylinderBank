#include "SmokeTest.hpp"

#include "CylinderBank/vulkan/Instance.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/presentation/present_frame.hpp"
#include "CylinderBank/vulkan/images/DepthTarget.hpp"
#include "SceneRenderer.hpp"
#include "WindowLifecycle.hpp"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>

namespace cb::sandbox
{
namespace
{

[[nodiscard]]
bool poll_quit_requested(::SDL_Window &window)
{
    auto const window_id = ::SDL_GetWindowID(&window);

    ::SDL_Event event { };

    while(::SDL_PollEvent(&event))
    {
        if(event.type == ::SDL_EVENT_QUIT
           || (event.type == ::SDL_EVENT_WINDOW_CLOSE_REQUESTED
               && event.window.windowID == window_id))
        {
            return true;
        }
    }

    return false;
}

} // namespace

void run_smoke_test(::SDL_Window &window,
                    cb::vulkan::RequestedExtensions const &required_extensions,
                    cb::vulkan::Instance const &instance,
                    vk::raii::SurfaceKHR const &surface,
                    cb::vulkan::PhysicalDevice const &physical_device,
                    cb::vulkan::LogicalDevice const &logical_device,
                    cb::vulkan::Swapchain const &swapchain,
                    std::span<cb::vulkan::PresentationFrame> frames,
                    std::span<std::optional<cb::vulkan::DepthTarget>> const depth_targets,
                    std::size_t &presented_count,
                    SceneRenderer const &renderer)
{
    auto const require = [](bool const condition, std::string_view const message)
    {
        if(!condition)
        {
            throw std::runtime_error { "Smoke test failed: " + std::string { message } };
        }
    };

    // Window and surface validity
    require(::SDL_GetWindowID(&window) != 0U, "Invalid SDL window ID");

    require(static_cast<bool>(*instance.native()), "Invalid Vulkan instance");
    require(static_cast<bool>(*surface), "Invalid Vulkan surface");

    // Instance extensions
    for(auto const &extension : required_extensions.required)
    {
        require(std::ranges::contains(instance.enabled_extensions(), extension),
                "Missing required instance extension: " + extension);
    }

    // Physical device and plan
    require(static_cast<bool>(*physical_device.native()), "Invalid physical device");

    auto const &plan = physical_device.plan();

    require(plan.present_queue_family_index.has_value(), "Missing presentation queue family");

    auto const graphics_index = plan.graphics_queue_family_index;
    auto const present_index = *plan.present_queue_family_index;

    // Independently query the selected device's queue capabilities
    auto const families = physical_device.native().getQueueFamilyProperties();

    require(graphics_index < families.size(), "Invalid graphics queue family index");
    require(present_index < families.size(), "Invalid presentation queue family index");

    require(families[graphics_index].queueCount > 0U, "Graphics queue family contains no queues");

    require(families[present_index].queueCount > 0U,
            "Presentation queue family contains no queues");

    require(static_cast<bool>(families[graphics_index].queueFlags & vk::QueueFlagBits::eGraphics),
            "Selected graphics queue family does not support graphics");

    require(physical_device.native().getSurfaceSupportKHR(present_index, *surface) == vk::True,
            "Selected presentation queue family does not support the surface");

    // Device extensions
    require(std::ranges::contains(plan.extensions, VK_KHR_SWAPCHAIN_EXTENSION_NAME),
            "Missing swapchain device extension");

    // Logical device and queues
    require(static_cast<bool>(*logical_device.native()), "Invalid logical device");

    require(logical_device.graphics_queue_family_index() == graphics_index,
            "Logical device graphics queue family does not match plan");

    require(logical_device.present_queue_family_index() == plan.present_queue_family_index,
            "Logical device presentation queue family does not match plan");

    require(static_cast<bool>(*logical_device.graphics_queue()), "Invalid graphics queue");

    auto const &present_queue = logical_device.present_queue();

    require(present_queue.has_value(), "Missing presentation queue");

    require(static_cast<bool>(**present_queue), "Invalid presentation queue");

    // Both roles should refer to the same native queue when sharing a family.
    if(graphics_index == present_index)
    {
        require(*logical_device.graphics_queue() == **present_queue,
                "Combined queue family roles refer to different queues");
    }

    // Surface compatibility
    require(!physical_device.native().getSurfaceFormatsKHR(*surface).empty(),
            "No supported surface formats");

    require(!physical_device.native().getSurfacePresentModesKHR(*surface).empty(),
            "No supported presentation modes");

    // Swapchain suitability
    require(swapchain.native() != nullptr, "Invalid swapchain");

    require(swapchain.config().extent.width > 0U && swapchain.config().extent.height > 0U,
            "Swapchain extent must be nonzero");

    require(swapchain.config().min_image_count <= swapchain.image_count(),
            "Swapchain must support minimum image count");

    for(auto i = 0U; i < swapchain.image_count(); ++i)
    {
        require(swapchain.image(i).image != nullptr, "Invalid swapchain image");
        require(swapchain.image(i).view != nullptr, "Invalid swapchain image view");
        require(swapchain.image(i).render_finished != nullptr, "Invalid swapchain image semaphore");
    }

    require(swapchain.image_count() > 0U, "Swapchain contains no images");

    require(swapchain.config().surface_format.format != vk::Format::eUndefined,
            "Invalid swapchain format");

    constexpr std::uint32_t frames_in_flight = 2U;
    require(frames.size() == frames_in_flight, "Expected two frames in flight");
    require(depth_targets.size() == frames.size(), "Expected one depth target per frame slot");

    std::array<std::size_t, frames_in_flight> presented_per_slot { };
    std::array<std::size_t, frames_in_flight> recorded_per_slot { };

    constexpr auto frame_count = 32U;
    constexpr auto max_attempts = 128U;
    std::uint32_t frame_index = 0U;

    for(auto i = 0U; i < max_attempts && presented_count < frame_count; ++i)
    {
        auto const &depth_target = depth_targets[frame_index].value();

        auto const recorder =
            [&renderer, &depth_target, &recorded_per_slot, slot = frame_index](
                vk::CommandBuffer const cmd,
                vk::ImageView const view,
                vk::Extent2D const extent)
            {
                renderer.record(cmd, view, extent, slot, depth_target);
                ++recorded_per_slot[slot];
            };

        auto const result =
            present_frame(logical_device, swapchain, frames[frame_index], recorder);

        require(!poll_quit_requested(window), "Window closed before smoke test completed");
        if(result == cb::vulkan::FrameResult::Presented)
        {
            ++presented_per_slot[frame_index];
            ++presented_count;
            frame_index = (frame_index + 1U) % frames_in_flight;
        }
        else if(result != cb::vulkan::FrameResult::TryAgain)
        {
            break;
        }

        // Compare the slot actually passed to SceneRenderer with the frame
        // selected for presentation on each successful frame or acquire retry.
        require(recorded_per_slot == presented_per_slot,
                "Scene recording slots do not match presented frame slots");
    }

    require(presented_count == frame_count, "Failed to present all smoke test frames");
    require(presented_per_slot[0] == frame_count / 2, "Failed to utilize frame slot zero");
    require(presented_per_slot[1] == frame_count / 2, "Failed to utilize frame slot one");
}

// ================================================================================================
[[nodiscard]]
std::optional<vk::Extent2D> wait_smoke_extent(::SDL_Window &window)
{
    while(!poll_quit_requested(window))
    {
        if(auto const extent = drawable_extent(window))
        {
            return extent;
        }

        ::SDL_WaitEventTimeout(nullptr, 50);
    }

    return std::nullopt;
}

} // namespace cb::sandbox
