#include "SDLVideo.hpp"

#include <SDL3/SDL_init.h>
#include <SDL3/SDL_vulkan.h>
#include <SDL3/SDL_video.h>

#include <cstdint>
#include <stdexcept>
#include <string>

namespace cb::sandbox
{

// ================================================================================================
SDLVideo::SDLVideo()
{
    if(!::SDL_Init(SDL_INIT_VIDEO))
    {
        auto const error = std::string { ::SDL_GetError() };
        ::SDL_Quit();

        throw std::runtime_error { "SDL initialization failed: " + error };
    }
}

// ================================================================================================
SDLVideo::~SDLVideo() noexcept
{
    ::SDL_Quit();
}

// ================================================================================================
[[nodiscard]]
SDLWindowPtr create_window()
{
    SDLWindowPtr window {
        ::SDL_CreateWindow("CylinderBank Sandbox",
                           1024,
                           768,
                           SDL_WINDOW_VULKAN
                           | SDL_WINDOW_RESIZABLE
                           | SDL_WINDOW_HIGH_PIXEL_DENSITY
                           | SDL_WINDOW_HIDDEN),
        &::SDL_DestroyWindow,
    };

    if(!window)
    {
        throw std::runtime_error {
            std::string { "Window creation failed: " } + ::SDL_GetError()
        };
    }

    return window;
}

// ================================================================================================
[[nodiscard]]
cb::vulkan::RequestedExtensions get_window_instance_extensions()
{
    std::uint32_t count = 0U;

    auto const names = ::SDL_Vulkan_GetInstanceExtensions(&count);

    if(!names)
    {
        throw std::runtime_error {
            std::string { "Could not obtain Vulkan extensions: " } + ::SDL_GetError(),
        };
    }

    cb::vulkan::RequestedExtensions extensions;
    extensions.required.reserve(count);

    for(std::uint32_t i = 0U; i < count; ++i)
    {
        extensions.required.emplace_back(names[i]);
    }

    return extensions;
}

// =================================================================================================
[[nodiscard]]
vk::raii::SurfaceKHR create_surface(cb::vulkan::Instance const &instance, ::SDL_Window &window)
{
    ::VkSurfaceKHR surface = VK_NULL_HANDLE;

    if(!::SDL_Vulkan_CreateSurface(&window,
                                   static_cast<VkInstance>(*instance.native()),
                                   nullptr,
                                   &surface))
    {
        throw std::runtime_error {
            std::string { "Surface creation failed: " } + ::SDL_GetError()
        };
    }

    return vk::raii::SurfaceKHR { instance.native(), surface };
}

// ===============================================================================================
[[nodiscard]]
vk::Extent2D get_window_pixel_extent(SDL_Window &window)
{
    int width = 0;
    int height = 0;
    if(!::SDL_GetWindowSizeInPixels(&window, &width, &height))
    {
        throw std::runtime_error {
            std::string { "Failed to query window size: " } + ::SDL_GetError()
        };
    }

    return {
        .width = static_cast<uint32_t>(width),
        .height = static_cast<uint32_t>(height),
    };
}

} // namespace cb::sandbox