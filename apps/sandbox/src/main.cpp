#include "SDLVideo.hpp"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_main.h>

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{

void run_event_loop(SDL_Window &window)
{
    auto const window_id = SDL_GetWindowID(&window);

    while(true)
    {
        SDL_Event event { };

        if(!SDL_WaitEvent(&event))
        {
            throw std::runtime_error { std::string { "Event wait failed: " } + SDL_GetError() };
        }

        if(event.type == SDL_EVENT_QUIT ||
           (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == window_id))
        {
            break;
        }
    }
}

} // namespace

using namespace cb::sandbox;

int main(int, char *[])
{
    SDLVideo const video;
    auto const window = create_window();

    cb::vulkan::Instance const instance {
        {
            .extensions = get_window_instance_extensions(),
            .validation = cb::vulkan::ValidationMode::Required,
        },
    };

    auto const surface = create_surface(instance, *window);

    run_event_loop(*window);

    return EXIT_SUCCESS;
}