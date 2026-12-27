#ifndef CB_SANDBOX_WINDOWLIFECYCLE_HPP
#define CB_SANDBOX_WINDOWLIFECYCLE_HPP

#include "ActivityState.hpp"

#if defined(__ANDROID__)
#include "SurfaceGate.hpp"
#endif

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_video.h>
#include <vulkan/vulkan.hpp>

#include <optional>

namespace cb::sandbox
{

void configure_platform();
[[nodiscard]] bool smoke_test_supported() noexcept;
void show_window(SDL_Window &window);

[[nodiscard]] std::optional<vk::Extent2D> drawable_extent(SDL_Window &window);

// A no-op on desktop. On Android the Java surfaceDestroyed callback must
// wait for this lease to be released after all Vulkan dependents unwind.
class NativeSurfaceLease final
{
public:
    NativeSurfaceLease();

    NativeSurfaceLease(NativeSurfaceLease const &) = delete;
    NativeSurfaceLease &operator=(NativeSurfaceLease const &) = delete;

    [[nodiscard]] explicit operator bool() const noexcept;

private:
#if defined(__ANDROID__)
    SurfaceLease _lease;
#endif
};

// Event state belongs to the application, not to a swapchain or device.
class WindowLifecycle final
{
public:
    explicit WindowLifecycle(SDL_Window &window);
    ~WindowLifecycle() noexcept;

    WindowLifecycle(WindowLifecycle const &) = delete;
    WindowLifecycle &operator=(WindowLifecycle const &) = delete;

    [[nodiscard]] SDL_Window &window() const noexcept
    {
        return _window;
    }

    [[nodiscard]] bool quit_requested() const noexcept
    {
        return _activity.quit_requested();
    }
    [[nodiscard]] bool ready_for_surface() const;
    [[nodiscard]] bool retirement_requested() const;

    // Only while no surface generation (and no lease) is active.
    void clear_retirement() noexcept
    {
        _activity.acknowledge_retirement();
    }

    void poll_events(bool surface_generation_active);
    [[nodiscard]] std::optional<vk::Extent2D> wait_extent();

    // Native window access is checked only while a lease is held.
    [[nodiscard]] bool native_window_available() const;
    [[nodiscard]] bool can_create_surface() const;

private:
    static bool SDLCALL watch_activity(void *userdata, SDL_Event *event) noexcept;
    void handle_event(SDL_Event const &event);

    SDL_Window &_window;
    SDL_WindowID _window_id;
    ActivityState _activity;
};

} // namespace cb::sandbox

#endif // CB_SANDBOX_WINDOWLIFECYCLE_HPP
