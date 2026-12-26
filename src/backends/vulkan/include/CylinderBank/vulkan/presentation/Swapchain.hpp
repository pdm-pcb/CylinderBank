#ifndef CYLINDERBANK_VULKAN_PRESENTATION_SWAPCHAIN_HPP
#define CYLINDERBANK_VULKAN_PRESENTATION_SWAPCHAIN_HPP

#include "CylinderBank/vulkan/presentation/swapchain_config.hpp"

#include <cstddef>
#include <vector>
#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

class LogicalDevice;

struct SwapchainImage final
{
    vk::Image image;
    vk::raii::ImageView view;
    vk::raii::Semaphore render_finished;
};

class Swapchain final
{
  public:
    Swapchain(LogicalDevice const &device,
              vk::raii::SurfaceKHR const &surface,
              vk::Extent2D requested_extent);

    Swapchain(LogicalDevice &&, vk::raii::SurfaceKHR const &, vk::Extent2D)       = delete;
    Swapchain(LogicalDevice const &&, vk::raii::SurfaceKHR const &, vk::Extent2D) = delete;
    Swapchain(LogicalDevice const &, vk::raii::SurfaceKHR &&, vk::Extent2D)       = delete;
    Swapchain(LogicalDevice const &, vk::raii::SurfaceKHR const &&, vk::Extent2D) = delete;

    Swapchain() = delete;
    ~Swapchain() noexcept = default;

    Swapchain(Swapchain const &) = delete;
    Swapchain(Swapchain &&) = delete;

    Swapchain &operator=(Swapchain const &) = delete;
    Swapchain &operator=(Swapchain &&) = delete;

    // Exercise: reject temporary parent objects.

    [[nodiscard]] auto const &native() const noexcept
    {
        return _native;
    }

    [[nodiscard]] auto const &config() const noexcept
    {
        return _config;
    }

    [[nodiscard]] std::size_t image_count() const noexcept
    {
        return _images.size();
    }

    [[nodiscard]] SwapchainImage const &image(std::uint32_t index) const
    {
        return _images.at(index);
    }

  private:
    SwapchainConfig             _config { };
    vk::raii::SwapchainKHR      _native { nullptr };
    std::vector<SwapchainImage> _images;
};

class SwapchainExtentUnavailable final : public std::runtime_error
{
public:
    SwapchainExtentUnavailable() : std::runtime_error("Swapchain extent unavailable.")
    { }
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_PRESENTATION_SWAPCHAIN_HPP