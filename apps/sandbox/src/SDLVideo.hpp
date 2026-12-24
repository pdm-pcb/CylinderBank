#ifndef CB_SANDBOX_SDLVIDEO_HPP
#define CB_SANDBOX_SDLVIDEO_HPP

#include "CylinderBank/vulkan/RequestedExtensions.hpp"
#include "CylinderBank/vulkan/Instance.hpp"

#include <SDL3/SDL_video.h>

#include <memory>

namespace cb::sandbox
{

// Owns the application's SDL lifetime; construct exactly once, on the main thread
class SDLVideo final
{
public:
    SDLVideo();
    ~SDLVideo() noexcept;

    SDLVideo(SDLVideo const &) = delete;
    SDLVideo(SDLVideo &&) = delete;

    SDLVideo & operator=(SDLVideo const &) = delete;
    SDLVideo & operator=(SDLVideo &&) = delete;
};

using SDLWindowPtr = std::unique_ptr<::SDL_Window, decltype(&::SDL_DestroyWindow)>;
[[nodiscard]]
SDLWindowPtr create_window();

[[nodiscard]] cb::vulkan::RequestedExtensions
get_window_instance_extensions();

[[nodiscard]]
vk::raii::SurfaceKHR create_surface(cb::vulkan::Instance const &instance, SDL_Window &window);

[[nodiscard]]
vk::Extent2D get_window_pixel_extent(SDL_Window &window);

} // cb::sandbox

#endif // CB_SANDBOX_SDLVIDEO_HPP