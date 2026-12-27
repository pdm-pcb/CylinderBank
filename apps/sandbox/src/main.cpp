#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "CylinderBank/vulkan/devices/physical_device_selection.hpp"
#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/presentation/Swapchain.hpp"
#include "CylinderBank/vulkan/presentation/present_frame.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"
#include "SDLVideo.hpp"

#if defined(__ANDROID__)
#include "AndroidSurface.hpp"
#endif

#include <SDL3/SDL_main.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <array>
#include <optional>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <span>
#include <vector>

namespace
{
constexpr std::size_t frames_in_flight = 2U;
using FrameSlots = std::array<cb::vulkan::PresentationFrame, frames_in_flight>;

#ifndef __ANDROID__
// ================================================================================================
[[nodiscard]]
std::filesystem::path triangle_shader_directory()
{
    auto const *base_path = ::SDL_GetBasePath();

    if(!base_path)
    {
        throw std::runtime_error {
            std::string { "Failed to locate application directory: " }
            + ::SDL_GetError()
        };
    }

    std::string_view const path_utf8 { base_path };

    std::filesystem::path const path_str {
        std::u8string(path_utf8.begin(), path_utf8.end())
    };

    return path_str / "shaders" / "triangle";
}
#endif // __ANDROID__

// ================================================================================================
[[nodiscard]]
std::vector<std::uint32_t> load_triangle_shader(
    std::string const &filename)
{
#if defined(__ANDROID__)
    auto const asset = std::string { "shaders/triangle/" } + filename;

    std::size_t size = 0U;

    std::unique_ptr<void, decltype(&::SDL_free)> data {
        ::SDL_LoadFile(asset.c_str(), &size),
        &::SDL_free
    };

    if(!data)
    {
        throw std::runtime_error {
            "Failed to load " + asset + ": " + ::SDL_GetError()
        };
    }

    if(size < 5U * sizeof(std::uint32_t)
       || size % sizeof(std::uint32_t) != 0U)
    {
        throw std::invalid_argument {
            "Invalid SPIR-V asset size: " + asset
        };
    }

    std::vector<std::uint32_t> words(size / sizeof(std::uint32_t));

    std::memcpy(words.data(), data.get(), size);

    cb::vulkan::validate_spirv_header(words);

    return words;
#else
    return cb::vulkan::load_spirv(
        triangle_shader_directory() / filename
    );
#endif
}

// ================================================================================================
void finish_presentable_generation(cb::vulkan::LogicalDevice const &logical_device,
                                   FrameSlots &frames)
{
    logical_device.native().waitIdle();
    for(auto &frame : frames)
    {
        cb::vulkan::recycle_frame(logical_device, frame);
    }
}

// ================================================================================================
void record_triangle(vk::CommandBuffer const cmd,
                     vk::ImageView const view,
                     vk::Extent2D const extent,
                     vk::Pipeline const pipeline)
{
    vk::RenderingAttachmentInfo const color_attachment {
        .imageView = view,
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue =
            vk::ClearValue {
            vk::ClearColorValue { std::array { 0.0f, 0.0f, 0.0f, 1.0f } },
        },
    };

    vk::RenderingInfo const rendering_info {
        .renderArea = {
            .offset = { .x = 0, .y = 0 },
            .extent = extent,
        },
        .layerCount = 1U,
        .colorAttachmentCount = 1U,
        .pColorAttachments = &color_attachment,
    };

    vk::Viewport const viewport {
        .x = 0.0f,
        .y = static_cast<float>(extent.height),
        .width = static_cast<float>(extent.width),
        .height = -static_cast<float>(extent.height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };

    vk::Rect2D const scissor {
        .offset = { .x = 0, .y = 0 },
        .extent = extent,
    };

    cmd.beginRendering(rendering_info);
    cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline);
    cmd.setViewport(0U, viewport);
    cmd.setScissor(0U, scissor);
    cmd.draw(3U,1U,0U,0U);
    cmd.endRendering();
}

// ================================================================================================
struct InteractiveState
{
    bool quit { false };
    bool foreground { true };
    bool retire_surface { false };
};

void handle_event(InteractiveState &state,
                  ::SDL_Event const &event,
                  ::SDL_WindowID const window_id)
{
    switch(event.type)
    {
    case ::SDL_EVENT_QUIT:
    case ::SDL_EVENT_TERMINATING:
        state.quit = true;
        break;

    case ::SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        if(event.window.windowID == window_id)
        {
            state.quit = true;
        }
        break;

    case ::SDL_EVENT_WILL_ENTER_BACKGROUND:
    case ::SDL_EVENT_DID_ENTER_BACKGROUND:
        if(state.foreground)
        {
            ::SDL_Log("Entered background");
        }
        state.foreground = false;
        state.retire_surface = true;
        break;

    case ::SDL_EVENT_DID_ENTER_FOREGROUND:
        if(!state.foreground)
        {
            ::SDL_Log("Entered foreground");
        }
        state.foreground = true;
        break;

#if defined(__ANDROID__)
    case ::SDL_EVENT_KEY_DOWN:
        if(event.key.scancode == ::SDL_SCANCODE_AC_BACK)
        {
            state.quit = true;
        }
        break;
#endif
    default:
        break;
    }
}

// ================================================================================================
[[nodiscard]]
bool surface_gate_ready()
{
#if defined(__ANDROID__)
    return cb::sandbox::android_surface_gate().ready();
#else
    return true;
#endif
}

// ================================================================================================
[[nodiscard]]
bool surface_retirement_requested(InteractiveState const &state)
{
    return state.retire_surface || !state.foreground || !surface_gate_ready();
}

// ================================================================================================
void poll_interactive_events(InteractiveState &state,
                             ::SDL_Window &window,
                             bool const surface_generation_active)
{
    auto const window_id = ::SDL_GetWindowID(&window);
    ::SDL_Event event { };

    // In a surface scope, leave promptly if the UI thread revokes the lease.
    while((!surface_generation_active || !surface_retirement_requested(state))
          && !state.quit && ::SDL_PollEvent(&event))
    {
        handle_event(state, event, window_id);
    }
}

// ================================================================================================
[[nodiscard]]
bool native_window_available(::SDL_Window &window)
{
#if defined(__ANDROID__)
    // Called only while leased. The pointer check alone is not a lifetime guarantee.
    return ::SDL_GetPointerProperty(
        ::SDL_GetWindowProperties(&window),
        SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER,
        nullptr) != nullptr;
#else
    (void)window;
    return true;
#endif
}

// ================================================================================================
[[nodiscard]]
std::optional<vk::Extent2D> drawable_extent(::SDL_Window &window)
{
    auto const extent = cb::sandbox::get_window_pixel_extent(window);
    auto const minimized = (::SDL_GetWindowFlags(&window) & SDL_WINDOW_MINIMIZED) != 0U;

    if(minimized || extent.width == 0U || extent.height == 0U)
    {
        return std::nullopt;
    }

    return extent;
}

// ================================================================================================
struct GenerationCounters
{
    std::size_t surface { 0U };
    std::size_t swapchain { 0U };
};

struct PresentationStats
{
    std::size_t generation;
    std::size_t presented { 0U };
};

void note_presented_frame(PresentationStats &stats)
{
    if(++stats.presented == 1U)
    {
        ::SDL_Log("Swapchain generation %zu: first frame presented", stats.generation);
    }
}

// ================================================================================================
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

// ================================================================================================
template <typename Recorder>
void run_smoke_test(::SDL_Window *window,
                    cb::vulkan::RequestedExtensions const &required_extensions,
                    cb::vulkan::Instance const &instance,
                    vk::raii::SurfaceKHR const &surface,
                    cb::vulkan::PhysicalDevice const &physical_device,
                    cb::vulkan::LogicalDevice const &logical_device,
                    cb::vulkan::Swapchain const &swapchain,
                    FrameSlots &frames,
                    PresentationStats &stats,
                    Recorder const &recorder_fn)
{
    auto const require = [](bool const condition, std::string_view const message)
    {
        if(!condition)
        {
            throw std::runtime_error { "Smoke test failed: " + std::string { message } };
        }
    };

    // Window and surface validity
    require(window != nullptr, "Invalid SDL window");
    require(::SDL_GetWindowID(window) != 0U, "Invalid SDL window ID");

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
        require(swapchain.image(i).render_finished != nullptr,
                "Invalid swapchain image semaphore");
    }

    require(swapchain.image_count() > 0U, "Swapchain contains no images");

    require(swapchain.config().surface_format.format != vk::Format::eUndefined,
            "Invalid swapchain format");

    std::array<std::size_t, frames_in_flight> presented_per_slot { };

    auto constexpr frame_count = 32U;
    auto &presented_count = stats.presented;

    try
    {
        auto constexpr max_attempts = 128U;
        std::size_t frame_index = 0U;

        for(auto i = 0U; i < max_attempts && presented_count < frame_count; ++i)
        {
            auto const result = present_frame(logical_device,
                                              swapchain,
                                              frames[frame_index],
                                              recorder_fn);

            require(!::poll_quit_requested(*window),
                    "Window closed before smoke test completed");
            if(result == cb::vulkan::FrameResult::Presented)
            {
                note_presented_frame(stats);
                ++presented_per_slot[frame_index];
                frame_index = (frame_index + 1U) % frames.size();
            }
            else if(result != cb::vulkan::FrameResult::TryAgain)
            {
                break;
            }
        }
    }
    catch(...)
    {
        try
        {
            logical_device.native().waitIdle();
        }
        catch(std::exception const &ex)
        {
            ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                           "Device wait idle failed: %s", ex.what());
        }

        throw;
    }

    ::finish_presentable_generation(logical_device, frames);

    require(presented_count == frame_count, "Failed to present all smoke test frames");
    require(presented_per_slot[0] == frame_count/2, "Failed to utilize frame slot zero");
    require(presented_per_slot[1] == frame_count/2, "Failed to utilize frame slot one");
}

// ================================================================================================
[[nodiscard]]
std::optional<vk::Extent2D> wait_drawable_extent(::SDL_Window &window)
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

// ================================================================================================
// Wait for a drawable extent without losing lifecycle events. A revoked lease
// must be released before we wait for another native surface.
[[nodiscard]]
std::optional<vk::Extent2D> wait_interactive_extent(::SDL_Window &window,
                                                    InteractiveState &state)
{
    while(!state.quit && !surface_retirement_requested(state))
    {
        poll_interactive_events(state, window, true);

        if(state.quit || surface_retirement_requested(state)
           || !native_window_available(window))
        {
            return std::nullopt;
        }

        if(auto const extent = drawable_extent(window))
        {
            return extent;
        }

        // Short, platform-independent backoff; never wait on the UI thread.
        ::SDL_Delay(25U);
    }

    return std::nullopt;
}

// ================================================================================================
enum class EventLoopResult : std::uint8_t
{
    Quit,
    RecreateSwapchain,
    RecreateSurface,
    SurfaceLost, // Recreate the surface, with a bounded retry budget.
};

struct EventLoopOutcome
{
    EventLoopResult result;
    char const *reason;
};

template <typename Recorder>
[[nodiscard]]
EventLoopOutcome run_event_loop(::SDL_Window &window,
                                InteractiveState &state,
                                cb::vulkan::LogicalDevice const &logical_device,
                                cb::vulkan::Swapchain const &swapchain,
                                vk::Extent2D const &requested_extent,
                                FrameSlots &frames,
                                PresentationStats &stats,
                                Recorder const &recorder_fn)
{
    EventLoopOutcome outcome { EventLoopResult::Quit, "quit" };

    try
    {
        std::size_t frame_index = 0U;

        while(!state.quit)
        {
            if(surface_retirement_requested(state))
            {
                outcome = { EventLoopResult::RecreateSurface, "lifecycle or gate revocation" };
                break;
            }

            poll_interactive_events(state, window, true);

            if(state.quit)
            {
                break;
            }

            if(surface_retirement_requested(state) || !native_window_available(window))
            {
                outcome = { EventLoopResult::RecreateSurface, "lifecycle or surface unavailable" };
                break;
            }

            auto const current_extent = drawable_extent(window);
            if(!current_extent || *current_extent != requested_extent)
            {
                outcome = { EventLoopResult::RecreateSwapchain, "drawable extent changed" };
                break;
            }

            // Closure between this check and present_frame is covered by the
            // outstanding lease. Do not start another frame after observing it.
            if(surface_retirement_requested(state))
            {
                outcome = { EventLoopResult::RecreateSurface, "lifecycle or gate revocation" };
                break;
            }

            auto const present_result = present_frame(logical_device,
                                                      swapchain,
                                                      frames[frame_index],
                                                      recorder_fn);

            if(present_result == cb::vulkan::FrameResult::SurfaceLost)
            {
                outcome = { EventLoopResult::SurfaceLost, "VK_ERROR_SURFACE_LOST_KHR" };
                break;
            }

            if(present_result == cb::vulkan::FrameResult::OutOfDate)
            {
                outcome = { EventLoopResult::RecreateSwapchain, "VK_ERROR_OUT_OF_DATE_KHR" };
                break;
            }

            if(present_result == cb::vulkan::FrameResult::Presented
               || present_result == cb::vulkan::FrameResult::PresentedSuboptimal)
            {
                note_presented_frame(stats);
                frame_index = (frame_index + 1U) % frames.size();
            }
            else if(present_result == cb::vulkan::FrameResult::TryAgain)
            {
                ::SDL_Delay(1U);
            }
        }
    }
    catch(...)
    {
        // In particular, do not recycle a fence after a failed submission.
        // The failure is fatal; make a best effort to drain before unwinding.
        try
        {
            logical_device.native().waitIdle();
        }
        catch(std::exception const &ex)
        {
            ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                           "Device wait idle failed: %s", ex.what());
        }

        throw;
    }

    // Drain with the swapchain, pipeline and surface still alive. This is the
    // existing core-WSI baseline, not a presentation-fence guarantee.
    ::finish_presentable_generation(logical_device, frames);

    return outcome;
}

// ================================================================================================
[[nodiscard]]
cb::vulkan::GraphicsPipeline
make_triangle_pipeline(cb::vulkan::LogicalDevice const &logical_device,
                       cb::vulkan::PipelineLayout const &layout,
                       vk::Format const color_format,
                       std::span<std::uint32_t const> const vertex_code,
                       std::span<std::uint32_t const> const fragment_code)
{
    using namespace cb::vulkan;

    ShaderModule const vertex   { logical_device, vertex_code };
    ShaderModule const fragment { logical_device, fragment_code };

    return GraphicsPipeline {
        logical_device,
        {
            .layout          = layout.handle(),
            .vertex_shader   = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format    = color_format,
        },
    };
}

// ================================================================================================
enum class SurfaceGenerationResult : std::uint8_t
{
    Quit,
    Retired,
    SurfaceLost,
    NotReady,
};

[[nodiscard]]
char const *surface_generation_reason(SurfaceGenerationResult const result)
{
    switch(result)
    {
    case SurfaceGenerationResult::Quit:
        return "quit or smoke test completed";
    case SurfaceGenerationResult::Retired:
        return "lifecycle retirement";
    case SurfaceGenerationResult::SurfaceLost:
        return "VK_ERROR_SURFACE_LOST_KHR";
    case SurfaceGenerationResult::NotReady:
        return "native surface not ready";
    }

    return "unknown";
}

// ================================================================================================
void log_api_version(char const *label, std::uint32_t const version)
{
    ::SDL_Log("%s Vulkan %u.%u.%u",
              label,
              vk::apiVersionMajor(version),
              vk::apiVersionMinor(version),
              vk::apiVersionPatch(version));
}

// ================================================================================================
// Owns all Vulkan objects dependent on the current native surface. On Android
// the caller owns the lease for this entire invocation, including unwinding.
[[nodiscard]]
SurfaceGenerationResult render_surface_generation(
    ::SDL_Window &window,
    cb::vulkan::RequestedExtensions const &required_extensions,
    cb::vulkan::Instance const &instance,
    std::span<std::uint32_t const> const vertex_code,
    std::span<std::uint32_t const> const fragment_code,
    InteractiveState &state,
    GenerationCounters &generations,
    bool const smoke_test,
    bool &made_progress)
{
    if(!smoke_test && surface_retirement_requested(state))
    {
        return SurfaceGenerationResult::Retired;
    }

    auto const surface = cb::sandbox::create_surface(instance, window);

    if(!smoke_test && surface_retirement_requested(state))
    {
        return SurfaceGenerationResult::Retired;
    }

    cb::vulkan::PhysicalDevice const physical_device { instance, { }, &surface };

    if(!physical_device.rejections().empty())
    {
        auto const report = cb::vulkan::format_physical_device_rejections(
            physical_device.rejections());
        ::SDL_Log("Rejected physical devices:\n%s", report.c_str());
    }

    auto const device_name = std::string { physical_device.name() };
    ::SDL_Log("Selected %s", device_name.c_str());

    if(!smoke_test && surface_retirement_requested(state))
    {
        return SurfaceGenerationResult::Retired;
    }

    cb::vulkan::LogicalDevice const logical_device { physical_device };
    log_api_version("Device", logical_device.api_version());

    cb::vulkan::PipelineLayout const pipeline_layout { logical_device };
    std::optional<cb::vulkan::GraphicsPipeline> pipeline;
    vk::SurfaceFormatKHR pipeline_format { };

    FrameSlots frames {
        cb::vulkan::PresentationFrame { logical_device },
        cb::vulkan::PresentationFrame { logical_device },
    };

#if !defined(__ANDROID__)
    // Preserve the existing desktop hidden-window startup. Android's Java
    // Activity owns surface visibility; don't invoke SDL_ShowWindow there.
    if((::SDL_GetWindowFlags(&window) & SDL_WINDOW_HIDDEN) != 0U)
    {
        if(!::SDL_ShowWindow(&window))
        {
            throw std::runtime_error {
                std::string { "Failed to show window: " } + ::SDL_GetError()
            };
        }
    }
#endif

    std::uint32_t completed_generations = 0U;
    std::uint32_t constexpr required_generations = 2U;

    while(true)
    {
        auto const requested_extent = smoke_test
            ? wait_drawable_extent(window)
            : wait_interactive_extent(window, state);

        if(!requested_extent)
        {
            if(smoke_test)
            {
                throw std::runtime_error {
                    "Smoke test failed to complete all swapchain generations."
                };
            }

            return state.quit
                ? SurfaceGenerationResult::Quit
                : SurfaceGenerationResult::Retired;
        }

        if(!smoke_test && surface_retirement_requested(state))
        {
            return SurfaceGenerationResult::Retired;
        }

        std::optional<cb::vulkan::Swapchain> swapchain;
        vk::SurfaceTransformFlagBitsKHR observed_transform { };
        try
        {
            // A diagnostic snapshot for rotation; Swapchain still negotiates
            // its own configuration using fresh capabilities.
            observed_transform =
                physical_device.native().getSurfaceCapabilitiesKHR(*surface).currentTransform;

            if(!smoke_test && surface_retirement_requested(state))
            {
                return SurfaceGenerationResult::Retired;
            }

            swapchain.emplace(logical_device, surface, *requested_extent);
        }
        catch(cb::vulkan::SwapchainExtentUnavailable const &)
        {
            ::SDL_Delay(25U);
            continue;
        }
        catch(vk::OutOfDateKHRError const &)
        {
            ::SDL_Delay(25U);
            continue;
        }

        PresentationStats stats { .generation = ++generations.swapchain };
        auto const &config = swapchain->config();

        ::SDL_Log("Surface %zu, swapchain %zu: begin, %ux%u, format=%s, "
                  "currentTransform=%s, preTransform=%s, presentMode=%s, images=%zu",
                  generations.surface,
                  stats.generation,
                  config.extent.width,
                  config.extent.height,
                  vk::to_string(config.surface_format.format).c_str(),
                  vk::to_string(observed_transform).c_str(),
                  vk::to_string(config.pre_transform).c_str(),
                  vk::to_string(config.present_mode).c_str(),
                  swapchain->image_count());

        // If the gate closed during swapchain construction, don't start a frame.
        if(!smoke_test && surface_retirement_requested(state))
        {
            swapchain.reset();
            ::SDL_Log("Swapchain generation %zu: retired (gate revoked), 0 frames presented",
                      stats.generation);
            return SurfaceGenerationResult::Retired;
        }

        EventLoopOutcome outcome { EventLoopResult::RecreateSwapchain, "smoke generation completed" };
        try
        {
            auto const surface_format = config.surface_format;
            if(!pipeline || pipeline_format != surface_format)
            {
                pipeline = ::make_triangle_pipeline(logical_device,
                                                    pipeline_layout,
                                                    surface_format.format,
                                                    vertex_code,
                                                    fragment_code);
                pipeline_format = surface_format;
            }

            auto const recorder_fn = [&pipeline](vk::CommandBuffer const cmd,
                                                 vk::ImageView const view,
                                                 vk::Extent2D const extent)
            {
                ::record_triangle(cmd, view, extent, pipeline->handle());
            };

            if(smoke_test)
            {
                ::run_smoke_test(&window,
                                 required_extensions,
                                 instance,
                                 surface,
                                 physical_device,
                                 logical_device,
                                 *swapchain,
                                 frames,
                                 stats,
                                 recorder_fn);

                ++completed_generations;
            }
            else
            {
                outcome = ::run_event_loop(window,
                                           state,
                                           logical_device,
                                           *swapchain,
                                           *requested_extent,
                                           frames,
                                           stats,
                                           recorder_fn);
            }
        }
        catch(...)
        {
            // The frame loops make a best-effort drain on fatal exceptions.
            // Pipeline creation and pre-frame assertions submit no work.
            swapchain.reset();
            ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                           "Swapchain generation %zu: failed; %zu frames presented",
                           stats.generation, stats.presented);
            throw;
        }

        made_progress = made_progress || stats.presented != 0U;

        // The frame loop has drained this generation before its destruction.
        swapchain.reset();
        ::SDL_Log("Swapchain generation %zu: retired (%s), %zu frames presented",
                  stats.generation, outcome.reason, stats.presented);

        if(smoke_test && completed_generations == required_generations)
        {
            return SurfaceGenerationResult::Quit;
        }

        switch(outcome.result)
        {
        case EventLoopResult::Quit:
            state.quit = true;
            return SurfaceGenerationResult::Quit;
        case EventLoopResult::RecreateSurface:
            return SurfaceGenerationResult::Retired;
        case EventLoopResult::SurfaceLost:
            return SurfaceGenerationResult::SurfaceLost;
        case EventLoopResult::RecreateSwapchain:
            // Same surface/device, fresh swapchain. Bound retry churn.
            if(!smoke_test)
            {
                if(surface_retirement_requested(state))
                {
                    return SurfaceGenerationResult::Retired;
                }

                ::SDL_Delay(25U);
            }
            break;
        }
    }
}

// ================================================================================================
[[nodiscard]]
SurfaceGenerationResult run_surface_generation(
    ::SDL_Window &window,
    cb::vulkan::RequestedExtensions const &required_extensions,
    cb::vulkan::Instance const &instance,
    std::span<std::uint32_t const> const vertex_code,
    std::span<std::uint32_t const> const fragment_code,
    InteractiveState &state,
    GenerationCounters &generations,
    bool const smoke_test,
    bool &made_progress)
{
#if defined(__ANDROID__)
    // Declared before the rendering scope. Even exception unwinding destroys
    // every surface-dependent Vulkan object before acknowledging retirement.
    auto &gate = cb::sandbox::android_surface_gate();
    cb::sandbox::SurfaceLease const lease { gate };

    if(!lease || surface_retirement_requested(state))
    {
        return SurfaceGenerationResult::Retired;
    }

    if(!native_window_available(window))
    {
        return SurfaceGenerationResult::NotReady;
    }

    if(surface_retirement_requested(state))
    {
        return SurfaceGenerationResult::Retired;
    }

    if(!drawable_extent(window))
    {
        return SurfaceGenerationResult::NotReady;
    }
#endif

    auto const generation = ++generations.surface;
    ::SDL_Log("Surface generation %zu: begin", generation);

    auto result = SurfaceGenerationResult::Retired;
    try
    {
        result = render_surface_generation(window,
                                           required_extensions,
                                           instance,
                                           vertex_code,
                                           fragment_code,
                                           state,
                                           generations,
                                           smoke_test,
                                           made_progress);
    }
    catch(vk::SurfaceLostKHRError const &)
    {
        // Includes surface-support/capability queries and construction.
        if(smoke_test)
        {
            ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                           "Surface generation %zu: lost during smoke test", generation);
            throw;
        }

        result = SurfaceGenerationResult::SurfaceLost;
    }
    catch(...)
    {
        ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                       "Surface generation %zu: unwound after fatal failure", generation);
        throw;
    }

    // Capture revocation while still leased; Java may reopen the gate
    // immediately after this function returns and the lease is released.
    if(result == SurfaceGenerationResult::SurfaceLost && surface_retirement_requested(state))
    {
        result = SurfaceGenerationResult::Retired;
    }

    ::SDL_Log("Surface generation %zu: Vulkan resources retired (%s)",
              generation, surface_generation_reason(result));

    return result;
}

// ================================================================================================
void log_new_diagnostics(cb::vulkan::DiagCollector const &diagnostics,
                         std::size_t &reported_count)
{
    auto const messages = diagnostics.snapshot();

    for(; reported_count < messages.size(); ++reported_count)
    {
        auto const &message = messages[reported_count];

        switch(message.severity)
        {
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo:
            ::SDL_Log("[Info] %s: %s", message.id.c_str(), message.text.c_str());
            break;
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning:
            ::SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                          "%s: %s", message.id.c_str(), message.text.c_str());
            break;
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eError:
            ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                           "%s: %s", message.id.c_str(), message.text.c_str());
            break;
        default:
            break;
        }
    }
}

} // namespace

// ================================================================================================
int main(int argc, char *argv[])
{
    bool const smoke_test = (argc == 2) && (std::string_view { argv[1] } == "--smoke-test");

    if(argc > 1 && !smoke_test)
    {
        std::cerr << "Usage: " << argv[0] << " [--smoke-test]\n";
        return EXIT_FAILURE;
    }

#if defined(__ANDROID__)
    if(smoke_test)
    {
        ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Android smoke mode is not yet supported");
        return EXIT_FAILURE;
    }
#endif

#if defined(CB_ANDROID_REQUIRE_VALIDATION)
    constexpr bool require_packaged_validation = true;
#else
    constexpr bool require_packaged_validation = false;
#endif

    auto const require_validation = smoke_test || require_packaged_validation;
    auto exit_code = EXIT_SUCCESS;
    auto const diagnostics = std::make_shared<cb::vulkan::DiagCollector>();
    std::size_t reported_diagnostics = 0U;

    try
    {
#if defined(__ANDROID__)
        ::SDL_SetHint(SDL_HINT_ANDROID_BLOCK_ON_PAUSE, "0");
        ::SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
#endif

        cb::sandbox::SDLVideo const video;
        ::SDL_Log("CylinderBank Sandbox started");

        auto const window = cb::sandbox::create_window();
        auto const required_extensions = cb::sandbox::get_window_instance_extensions();

        cb::vulkan::Instance const instance {
            {
                .extensions = required_extensions,
                .validation = require_validation
                    ? cb::vulkan::ValidationMode::Required
                    : cb::vulkan::ValidationMode::Preferred,
                .synchronization_validation = require_packaged_validation,
                .diagnostics = diagnostics,
            },
        };

        log_api_version("Instance", instance.api_version());
        ::SDL_Log("Vulkan validation: %s",
                  instance.validation_enabled() ? "enabled" : "disabled");
        log_new_diagnostics(*diagnostics, reported_diagnostics);

        // APK/desktop file access belongs to the application scope, before
        // acquiring any lease. GPU modules are created per pipeline.
        auto const vertex_code   = load_triangle_shader("01triangle.vert.spv");
        auto const fragment_code = load_triangle_shader("01triangle.frag.spv");

        InteractiveState state;
        GenerationCounters generations;

        // The desktop smoke test remains a single surface generation with two
        // swapchains, each completing 32 presentations.
        if(smoke_test)
        {
            bool made_progress = false;
            auto const result = run_surface_generation(*window,
                                                       required_extensions,
                                                       instance,
                                                       vertex_code,
                                                       fragment_code,
                                                       state,
                                                       generations,
                                                       smoke_test,
                                                       made_progress);
            if(result != SurfaceGenerationResult::Quit)
            {
                throw std::runtime_error { "Smoke test failed to complete." };
            }
        }
        else
        {
            std::uint32_t consecutive_surface_losses = 0U;
            std::uint32_t constexpr max_surface_loss_retries = 3U;

            while(!state.quit)
            {
                // No lease is held here. Consume lifecycle events even when
                // Android currently has no drawable native surface.
                poll_interactive_events(state, *window, false);

                if(state.quit)
                {
                    break;
                }

                if(surface_retirement_requested(state))
                {
                    consecutive_surface_losses = 0U;
                }

                // Any previous generation has already unwound at this point.
                // A queued background+foreground pair cannot erase retirement
                // while a generation is active.
                state.retire_surface = false;

                if(!state.foreground || !surface_gate_ready())
                {
                    ::SDL_Delay(25U);
                    continue;
                }

                bool made_progress = false;
                auto const result = run_surface_generation(*window,
                                                           required_extensions,
                                                           instance,
                                                           vertex_code,
                                                           fragment_code,
                                                           state,
                                                           generations,
                                                           false,
                                                           made_progress);

                // The lease and every surface resource have now been released.
                if(result == SurfaceGenerationResult::Quit)
                {
                    state.quit = true;
                    break;
                }

                if(made_progress || result == SurfaceGenerationResult::Retired)
                {
                    consecutive_surface_losses = 0U;
                }

                if(result == SurfaceGenerationResult::SurfaceLost)
                {
                    if(++consecutive_surface_losses > max_surface_loss_retries)
                    {
                        throw std::runtime_error {
                            "Repeated Vulkan surface loss without rendering progress."
                        };
                    }

                    ::SDL_Log("Retrying lost surface (%u/%u)",
                              consecutive_surface_losses, max_surface_loss_retries);
                    ::SDL_Delay(50U);
                }
                else
                {
                    ::SDL_Delay(25U);
                }

                log_new_diagnostics(*diagnostics, reported_diagnostics);
            }
        }
    }
    catch(std::exception const &ex)
    {
        ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "%s", ex.what());
        exit_code = EXIT_FAILURE;
    }
    catch(...)
    {
        ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Unknown fatal exception");
        exit_code = EXIT_FAILURE;
    }

    // Includes diagnostics emitted during destruction of all Vulkan objects.
    log_new_diagnostics(*diagnostics, reported_diagnostics);

    auto const dropped_count = diagnostics->dropped_messages_count();
    auto const has_errors = diagnostics->has_errors();
    auto const has_warnings = diagnostics->has_warnings();

    if(dropped_count != 0U)
    {
        ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                       "Diagnostics dropped %zu messages.", dropped_count);
    }

    if(require_validation && (has_errors || has_warnings || dropped_count != 0U))
    {
        exit_code = EXIT_FAILURE;
    }

    ::SDL_Log("CylinderBank Sandbox exiting (code=%d, warnings=%s, errors=%s, dropped=%zu)",
              exit_code,
              has_warnings ? "yes" : "no",
              has_errors ? "yes" : "no",
              dropped_count);

    return exit_code;
}
