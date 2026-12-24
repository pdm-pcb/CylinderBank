#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/presentation/Swapchain.hpp"

#include <type_traits>
#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

static_assert(!std::is_default_constructible_v<Swapchain>);
static_assert(!std::is_copy_constructible_v<Swapchain>);
static_assert(!std::is_copy_assignable_v<Swapchain>);
static_assert(!std::is_move_constructible_v<Swapchain>);
static_assert(!std::is_move_assignable_v<Swapchain>);
static_assert(std::is_nothrow_destructible_v<Swapchain>);

// Accept lvalue parents.
static_assert(
    std::is_constructible_v<Swapchain, LogicalDevice &, vk::raii::SurfaceKHR &, vk::Extent2D>);

static_assert(std::is_constructible_v<Swapchain,
                                      LogicalDevice const &,
                                      vk::raii::SurfaceKHR const &,
                                      vk::Extent2D>);

// Reject temporary logical devices.
static_assert(!std::is_constructible_v<Swapchain,
                                       LogicalDevice &&,
                                       vk::raii::SurfaceKHR const &,
                                       vk::Extent2D>);

static_assert(!std::is_constructible_v<Swapchain,
                                       LogicalDevice const &&,
                                       vk::raii::SurfaceKHR const &,
                                       vk::Extent2D>);

// Reject temporary surfaces.
static_assert(!std::is_constructible_v<Swapchain,
                                       LogicalDevice const &,
                                       vk::raii::SurfaceKHR &&,
                                       vk::Extent2D>);

static_assert(!std::is_constructible_v<Swapchain,
                                       LogicalDevice const &,
                                       vk::raii::SurfaceKHR const &&,
                                       vk::Extent2D>);

} // namespace cb::vulkan