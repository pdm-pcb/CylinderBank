#include "Presentation.hpp"

#include "CylinderBank/vulkan/Instance.hpp"
#include "CylinderBank/vulkan/RequestedExtensions.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "CylinderBank/vulkan/devices/physical_device_selection.hpp"
#include "CylinderBank/vulkan/presentation/PresentationFrame.hpp"
#include "CylinderBank/vulkan/presentation/Swapchain.hpp"
#include "CylinderBank/vulkan/presentation/present_frame.hpp"
#include "CylinderBank/vulkan/memory/MemoryAllocator.hpp"

#include "CylinderBank/vulkan/images/DepthTarget.hpp"
#include "Diagnostics.hpp"
#include "SDLVideo.hpp"
#include "SceneRenderer.hpp"
#include "SmokeTest.hpp"
#include "WindowLifecycle.hpp"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_timer.h>

#include <vulkan/vulkan.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <optional>
#include <stdexcept>
#include <string>

namespace cb::sandbox
{
namespace
{

constexpr std::uint32_t frames_in_flight = 2U;
using FrameSlots = std::array<cb::vulkan::PresentationFrame, frames_in_flight>;

enum class FrameLoopResult
{
    Quit,
    RecreateSwapchain,
    RecreateSurface,
    SurfaceLost,
};

struct FrameLoopOutcome
{
    FrameLoopResult result;
    char const *reason;
};

enum class SurfaceResult
{
    Quit,
    Retired,
    SurfaceLost,
    NotReady,
};

struct SurfaceOutcome
{
    SurfaceResult result;
    bool made_progress { false };
};

// Non-owning application dependencies, plus presentation-only state.
// This object never owns GPU resources.
struct Session
{
    cb::vulkan::RequestedExtensions const &required_extensions;
    cb::vulkan::Instance const &instance;
    SceneShaders const &shaders;
    WindowLifecycle &lifecycle;
    bool smoke_test { false };
    std::size_t surface_generation { 0U };
    std::size_t swapchain_generation { 0U };
};

// ================================================================================================
void finish_presentable_generation(cb::vulkan::LogicalDevice const &logical_device, FrameSlots &frames)
{
    // Existing core-WSI baseline, not a presentation-fence guarantee.
    logical_device.native().waitIdle();
    for(auto &frame : frames)
    {
        cb::vulkan::recycle_frame(logical_device, frame);
    }
}

// ================================================================================================
void wait_idle_after_failure(cb::vulkan::LogicalDevice const &logical_device) noexcept
{
    // If a submit failed after fence reset, recycling that slot may wait on
    // an unsignaled fence. Drain the device on a best-effort basis instead.
    try
    {
        logical_device.native().waitIdle();
    }
    catch(std::exception const &ex)
    {
        ::SDL_LogError(::SDL_LOG_CATEGORY_APPLICATION, "Device wait idle failed: %s", ex.what());
    }
    catch(...)
    {
        ::SDL_LogError(::SDL_LOG_CATEGORY_APPLICATION, "Unknown device wait idle failure");
    }
}

// ================================================================================================
[[nodiscard]]
FrameLoopOutcome run_frames(Session const &session,
                            cb::vulkan::LogicalDevice const &logical_device,
                            cb::vulkan::Swapchain const &swapchain,
                            vk::Extent2D const requested_extent,
                            FrameSlots &frames,
                            std::span<std::optional<cb::vulkan::DepthTarget>> const depth_targets,
                            SceneRenderer const &renderer,
                            std::size_t &presented_count)
{
    if(depth_targets.size() != frames.size())
    {
        throw std::logic_error { "Each presentation frame requires a depth target." };
    }

    std::uint32_t frame_index = 0U;

    while(!session.lifecycle.quit_requested())
    {
        if(session.lifecycle.retirement_requested())
        {
            return {
                .result = FrameLoopResult::RecreateSurface,
                .reason = "lifecycle or gate revocation",
            };
        }

        session.lifecycle.poll_events(true);

        if(session.lifecycle.quit_requested())
        {
            break;
        }

        if(session.lifecycle.retirement_requested() || !session.lifecycle.native_window_available())
        {
            return {
                .result = FrameLoopResult::RecreateSurface,
                .reason = "lifecycle or surface unavailable",
            };
        }

        auto const current_extent = drawable_extent(session.lifecycle.window());
        if(!current_extent || *current_extent != requested_extent)
        {
            return {
                .result = FrameLoopResult::RecreateSwapchain,
                .reason = "drawable extent changed",
            };
        }

        // Closure between this check and present_frame remains covered by
        // the lease; do not start another frame after observing revocation.
        if(session.lifecycle.retirement_requested())
        {
            return {
                .result = FrameLoopResult::RecreateSurface,
                .reason = "lifecycle or gate revocation",
            };
        }

        // The render iteration is the future handoff point for a scene
        // snapshot; simulation ownership and fixed ticks stay outside WSI.
        auto const &depth_target = depth_targets[frame_index].value();

        auto const recorder =
            [&renderer, &depth_target, slot = frame_index](
                vk::CommandBuffer const cmd,
                vk::ImageView const view,
                vk::Extent2D const extent)
            {
                renderer.record(cmd, view, extent, slot, depth_target);
            };

        auto const result = present_frame(logical_device, swapchain, frames[frame_index], recorder);

        switch(result)
        {
        case cb::vulkan::FrameResult::SurfaceLost:
            return {
                .result = FrameLoopResult::SurfaceLost,
                .reason = "VK_ERROR_SURFACE_LOST_KHR",
            };

        case cb::vulkan::FrameResult::OutOfDate:
            return {
                .result = FrameLoopResult::RecreateSwapchain,
                .reason = "VK_ERROR_OUT_OF_DATE_KHR",
            };

        case cb::vulkan::FrameResult::Presented:
        case cb::vulkan::FrameResult::PresentedSuboptimal:
            if(++presented_count == 1U)
            {
                ::SDL_Log("Swapchain generation %zu: first frame presented",
                          session.swapchain_generation);
            }
            frame_index = (frame_index + 1U) % frames_in_flight;
            break;

        case cb::vulkan::FrameResult::TryAgain:
            ::SDL_Delay(1U);
            break;
        }
    }

    return { .result = FrameLoopResult::Quit, .reason = "quit" };
}

// ================================================================================================
// All device/scene resources are scoped to this invocation. The caller
// holds the native-surface lease, including during exception unwinding.
[[nodiscard]]
SurfaceResult render_surface(Session &session, bool &made_progress)
{
    if(!session.smoke_test && session.lifecycle.retirement_requested())
    {
        return SurfaceResult::Retired;
    }

    auto const surface = create_surface(session.instance, session.lifecycle.window());

    if(!session.smoke_test && session.lifecycle.retirement_requested())
    {
        return SurfaceResult::Retired;
    }

    cb::vulkan::PhysicalDevice const physical_device { session.instance, { }, &surface };
    if(!physical_device.rejections().empty())
    {
        auto const report =
            cb::vulkan::format_physical_device_rejections(physical_device.rejections());
        ::SDL_Log("Rejected physical devices:\n%s", report.c_str());
    }

    auto const device_name = std::string { physical_device.name() };
    ::SDL_Log("Selected %s", device_name.c_str());

    if(!session.smoke_test && session.lifecycle.retirement_requested())
    {
        return SurfaceResult::Retired;
    }

    cb::vulkan::LogicalDevice const logical_device { physical_device };
    log_api_version("Device", logical_device.api_version());

    cb::vulkan::MemoryAllocator const allocator { logical_device };

    SceneRenderer renderer { logical_device, allocator, frames_in_flight };
    FrameSlots frames {
        cb::vulkan::PresentationFrame { logical_device },
        cb::vulkan::PresentationFrame { logical_device },
    };

    show_window(session.lifecycle.window());

    std::uint32_t completed_smoke_generations = 0U;
    constexpr std::uint32_t required_smoke_generations = 2U;

    while(true)
    {
        auto const requested_extent = session.smoke_test
            ? wait_smoke_extent(session.lifecycle.window())
            : session.lifecycle.wait_extent();

        if(!requested_extent)
        {
            if(session.smoke_test)
            {
                throw std::runtime_error {
                    "Smoke test failed to complete all swapchain generations."
                };
            }

            return session.lifecycle.quit_requested()
                ? SurfaceResult::Quit
                : SurfaceResult::Retired;
        }

        if(!session.smoke_test && session.lifecycle.retirement_requested())
        {
            return SurfaceResult::Retired;
        }

        std::optional<cb::vulkan::Swapchain> swapchain;
        try
        {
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

        auto const generation = ++session.swapchain_generation;
        std::size_t presented_count = 0U;

        // If revocation happened during construction, submit no work.
        if(!session.smoke_test && session.lifecycle.retirement_requested())
        {
            return SurfaceResult::Retired;
        }

        auto const &config = swapchain->config();
        ::SDL_Log("Surface %zu, swapchain %zu: begin, %ux%u, format=%s, preTransform=%s, "
                  "presentMode=%s, images=%zu",
                  session.surface_generation,
                  generation,
                  config.extent.width,
                  config.extent.height,
                  vk::to_string(config.surface_format.format).c_str(),
                  vk::to_string(config.pre_transform).c_str(),
                  vk::to_string(config.present_mode).c_str(),
                  swapchain->image_count());

        FrameLoopOutcome outcome {
            FrameLoopResult::RecreateSwapchain,
            "smoke generation completed",
        };

        std::array<std::optional<cb::vulkan::DepthTarget>, frames_in_flight> depth_targets;

        try
        {
            for(auto &target : depth_targets)
            {
                target.emplace(allocator,
                               logical_device,
                               cb::vulkan::DepthTarget::DepthConfig {
                                   .extent = swapchain->config().extent,
                               });
            }

            renderer.prepare_swapchain(config.surface_format,
                                       depth_targets.front()->format(),
                                       session.shaders);

            if(session.smoke_test)
            {
                run_smoke_test(session.lifecycle.window(),
                               session.required_extensions,
                               session.instance,
                               surface,
                               physical_device,
                               logical_device,
                               *swapchain,
                               frames,
                               depth_targets,
                               presented_count,
                               renderer);
                ++completed_smoke_generations;
            }
            else
            {
                outcome = run_frames(session,
                                     logical_device,
                                     *swapchain,
                                     *requested_extent,
                                     frames,
                                     depth_targets,
                                     renderer,
                                     presented_count);
            }

            finish_presentable_generation(logical_device, frames);
        }
        catch(...)
        {
            wait_idle_after_failure(logical_device);
            ::SDL_LogError(::SDL_LOG_CATEGORY_APPLICATION,
                           "Swapchain generation %zu: failed; %zu frames presented",
                           generation, presented_count);
            throw;
        }

        made_progress = made_progress || presented_count != 0U;
        // Retire any future swapchain-dependent owners here, before the
        // swapchain itself. The normal generation drain has completed.
        swapchain.reset();
        ::SDL_Log("Swapchain generation %zu: retired (%s), %zu frames presented",
                  generation, outcome.reason, presented_count);

        if(session.smoke_test && completed_smoke_generations == required_smoke_generations)
        {
            return SurfaceResult::Quit;
        }

        switch(outcome.result)
        {
        case FrameLoopResult::Quit:
            return SurfaceResult::Quit;

        case FrameLoopResult::RecreateSurface:
            return SurfaceResult::Retired;

        case FrameLoopResult::SurfaceLost:
            return SurfaceResult::SurfaceLost;

        case FrameLoopResult::RecreateSwapchain:
            if(!session.smoke_test)
            {
                if(session.lifecycle.retirement_requested())
                {
                    return SurfaceResult::Retired;
                }

                ::SDL_Delay(25U);
            }
            break;
        }
    }
}

// ================================================================================================
[[nodiscard]] SurfaceOutcome run_surface_generation(Session &session)
{
    // Must outlive render_surface and every resource created in that scope.
    NativeSurfaceLease const lease;
    if(!lease || (!session.smoke_test && session.lifecycle.retirement_requested()))
    {
        return { .result = SurfaceResult::Retired };
    }

    if(!session.lifecycle.can_create_surface())
    {
        return { .result = SurfaceResult::NotReady };
    }

    auto const generation = ++session.surface_generation;
    ::SDL_Log("Surface generation %zu: begin", generation);

    SurfaceOutcome outcome { .result = SurfaceResult::Retired };
    try
    {
        outcome.result = render_surface(session, outcome.made_progress);
    }
    catch(vk::SurfaceLostKHRError const &)
    {
        if(session.smoke_test)
        {
            ::SDL_LogError(::SDL_LOG_CATEGORY_APPLICATION,
                           "Surface generation %zu: lost during smoke test",
                           generation);
            throw;
        }

        outcome.result = SurfaceResult::SurfaceLost;
    }
    catch(...)
    {
        ::SDL_LogError(::SDL_LOG_CATEGORY_APPLICATION,
                       "Surface generation %zu: unwound after fatal failure",
                       generation);
        throw;
    }

    // Observe revocation before releasing the lease: Java may reopen the
    // gate immediately after the lease destructor acknowledges retirement.
    if(outcome.result == SurfaceResult::SurfaceLost && session.lifecycle.retirement_requested())
    {
        outcome.result = SurfaceResult::Retired;
    }

    ::SDL_Log("Surface generation %zu: Vulkan resources retired", generation);
    return outcome;
}

} // namespace

// ================================================================================================
void run_presentation(WindowLifecycle &lifecycle,
                      cb::vulkan::RequestedExtensions const &required_extensions,
                      cb::vulkan::Instance const &instance,
                      SceneShaders const &shaders,
                      Diagnostics &diagnostics,
                      bool const smoke_test)
{
    Session session {
        .required_extensions = required_extensions,
        .instance = instance,
        .shaders = shaders,
        .lifecycle = lifecycle,
        .smoke_test = smoke_test,
    };

    if(smoke_test)
    {
        if(run_surface_generation(session).result != SurfaceResult::Quit)
        {
            throw std::runtime_error { "Smoke test failed to complete." };
        }
        return;
    }

    std::uint32_t consecutive_surface_losses = 0U;
    constexpr std::uint32_t max_surface_loss_retries = 3U;

    while(!session.lifecycle.quit_requested())
    {
        // No lease here; keep consuming events even with no native surface.
        session.lifecycle.poll_events(false);
        if(session.lifecycle.quit_requested())
        {
            break;
        }

        if(session.lifecycle.retirement_requested())
        {
            consecutive_surface_losses = 0U;
        }

        session.lifecycle.clear_retirement();
        if(!session.lifecycle.ready_for_surface())
        {
            ::SDL_Delay(25U);
            continue;
        }

        auto const outcome = run_surface_generation(session);

        if(outcome.result == SurfaceResult::Quit)
        {
            break;
        }

        if(outcome.made_progress || outcome.result == SurfaceResult::Retired)
        {
            consecutive_surface_losses = 0U;
        }

        if(outcome.result == SurfaceResult::SurfaceLost)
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

        diagnostics.flush();
    }
}

} // namespace cb::sandbox
