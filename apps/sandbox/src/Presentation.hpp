#ifndef CB_SANDBOX_PRESENTATION_HPP
#define CB_SANDBOX_PRESENTATION_HPP

namespace cb::vulkan
{

class Instance;
struct RequestedExtensions;

} // namespace cb::vulkan

namespace cb::sandbox
{
class Diagnostics;
class WindowLifecycle;
struct SceneShaders;

// Owns surface/device and swapchain generations. The caller owns the SDL
// window, Vulkan instance, CPU-side assets and diagnostics.
void run_presentation(WindowLifecycle &lifecycle,
                      cb::vulkan::RequestedExtensions const &required_extensions,
                      cb::vulkan::Instance const &instance,
                      SceneShaders const &shaders,
                      Diagnostics &diagnostics,
                      bool smoke_test);

} // namespace cb::sandbox

#endif // CB_SANDBOX_PRESENTATION_HPP
