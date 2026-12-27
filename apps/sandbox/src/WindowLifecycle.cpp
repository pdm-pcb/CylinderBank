#include "WindowLifecycle.hpp"

#include "SDLVideo.hpp"

#if defined(__ANDROID__)
#include "AndroidSurface.hpp"
#endif

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_properties.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <stdexcept>
#include <string>

namespace cb::sandbox
{
namespace
{

[[nodiscard]] bool surface_gate_ready()
{
#if defined(__ANDROID__)
    return android_surface_gate().ready();
#else
    return true;
#endif
}

} // namespace

void configure_platform()
{
#if defined(__ANDROID__)
    ::SDL_SetHint(SDL_HINT_ANDROID_BLOCK_ON_PAUSE, "0");
    ::SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
#endif
}

bool smoke_test_supported() noexcept
{
#if defined(__ANDROID__)
    return false;
#else
    return true;
#endif
}

void show_window(SDL_Window &window)
{
#if !defined(__ANDROID__)
    if((::SDL_GetWindowFlags(&window) & SDL_WINDOW_HIDDEN) != 0U)
    {
        if(!::SDL_ShowWindow(&window))
        {
            throw std::runtime_error {
                std::string { "Failed to show window: " } + ::SDL_GetError()
            };
        }
    }
#else
    (void)window; // Java owns surface visibility.
#endif
}

std::optional<vk::Extent2D> drawable_extent(SDL_Window &window)
{
    auto const extent = get_window_pixel_extent(window);
    auto const minimized = (::SDL_GetWindowFlags(&window) & SDL_WINDOW_MINIMIZED) != 0U;

    if(minimized || extent.width == 0U || extent.height == 0U)
    {
        return std::nullopt;
    }

    return extent;
}

NativeSurfaceLease::NativeSurfaceLease()
#if defined(__ANDROID__)
    : _lease { android_surface_gate() }
#endif
{
}

NativeSurfaceLease::operator bool() const noexcept
{
#if defined(__ANDROID__)
    return static_cast<bool>(_lease);
#else
    return true;
#endif
}

WindowLifecycle::WindowLifecycle(SDL_Window &window)
    : _window { window },
      _window_id { ::SDL_GetWindowID(&window) }
{
    // SDL_SendAppEvent dispatches lifecycle events to watchers without
    // queuing them for SDL_PollEvent. The callback never touches Vulkan.
    if(!::SDL_AddEventWatch(&watch_activity, this))
    {
        throw std::runtime_error {
            std::string { "Failed to watch SDL application events: " } + ::SDL_GetError()
        };
    }
}

WindowLifecycle::~WindowLifecycle() noexcept
{
    ::SDL_RemoveEventWatch(&watch_activity, this);
}

bool SDLCALL WindowLifecycle::watch_activity(void *userdata, SDL_Event *event) noexcept
{
    auto &activity = static_cast<WindowLifecycle *>(userdata)->_activity;

    switch(event->type)
    {
    case SDL_EVENT_TERMINATING:
        activity.request_quit();
        break;

    case SDL_EVENT_WILL_ENTER_BACKGROUND:
    case SDL_EVENT_DID_ENTER_BACKGROUND:
        activity.enter_background();
        break;

    case SDL_EVENT_DID_ENTER_FOREGROUND:
        activity.enter_foreground();
        break;

    default:
        break;
    }

    return true; // An event watch does not filter events.
}

void WindowLifecycle::handle_event(SDL_Event const &event)
{
    switch(event.type)
    {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_TERMINATING:
        _activity.request_quit();
        break;

    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        if(event.window.windowID == _window_id)
        {
            _activity.request_quit();
        }
        break;

#if defined(__ANDROID__)
    case SDL_EVENT_KEY_DOWN:
        if(event.key.scancode == SDL_SCANCODE_AC_BACK)
        {
            _activity.request_quit();
        }
        break;
#endif

    default:
        break;
    }
}

bool WindowLifecycle::ready_for_surface() const
{
    return _activity.foreground() && surface_gate_ready();
}

bool WindowLifecycle::retirement_requested() const
{
    return _activity.retirement_requested() || !surface_gate_ready();
}

void WindowLifecycle::poll_events(bool const surface_generation_active)
{
    SDL_Event event { };

    // Revocation takes priority over pumping events while a lease is held.
    while((!surface_generation_active || !retirement_requested()) && !quit_requested()
          && ::SDL_PollEvent(&event))
    {
        handle_event(event);
    }
}

bool WindowLifecycle::native_window_available() const
{
#if defined(__ANDROID__)
    return ::SDL_GetPointerProperty(::SDL_GetWindowProperties(&_window),
                                    SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER,
                                    nullptr) != nullptr;
#else
    return true;
#endif
}

bool WindowLifecycle::can_create_surface() const
{
#if defined(__ANDROID__)
    return native_window_available() && !retirement_requested() && drawable_extent(_window);
#else
    return true;
#endif
}

std::optional<vk::Extent2D> WindowLifecycle::wait_extent()
{
    while(!quit_requested() && !retirement_requested())
    {
        poll_events(true);

        if(quit_requested() || retirement_requested() || !native_window_available())
        {
            return std::nullopt;
        }

        if(auto const extent = drawable_extent(_window))
        {
            return extent;
        }

        ::SDL_Delay(25U);
    }

    return std::nullopt;
}

} // namespace cb::sandbox
