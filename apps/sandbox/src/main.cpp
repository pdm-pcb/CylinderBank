#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "SDLVideo.hpp"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_main.h>

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{

void run_event_loop(::SDL_Window &window)
{
    auto const window_id = ::SDL_GetWindowID(&window);

    while(true)
    {
        ::SDL_Event event { };

        if(!::SDL_WaitEvent(&event))
        {
            throw std::runtime_error {
                std::string { "Event wait failed: " } + ::SDL_GetError()
            };
        }

        if(event.type == ::SDL_EVENT_QUIT ||
           (event.type == ::SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == window_id))
        {
            break;
        }
    }
}

}

int main(int, char *[])
{
    cb::sandbox::SDLVideo const video;
    auto const window = cb::sandbox::create_window();

    cb::vulkan::Instance const instance {
        {
            .extensions = cb::sandbox::get_window_instance_extensions(),
            .validation = cb::vulkan::ValidationMode::Required,
        },
    };

    auto const surface = cb::sandbox::create_surface(instance, *window);

    cb::vulkan::PhysicalDevice const physical_device {
        instance,
        { },
        &surface
    };

    ::run_event_loop(*window);

    return EXIT_SUCCESS;
}