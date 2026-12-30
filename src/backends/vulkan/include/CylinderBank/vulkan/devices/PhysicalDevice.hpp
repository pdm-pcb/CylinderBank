#ifndef CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_HPP
#define CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_HPP

#include "CylinderBank/vulkan/devices/physical_device_selection.hpp"
#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"

#include <string>
#include <string_view>
#include <vector>

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

class Instance;

class PhysicalDevice final
{
public:
    explicit PhysicalDevice(
        Instance const &instance,
        PhysicalDeviceRequests const &requirements = { },
        vk::raii::SurfaceKHR const *surface = nullptr
    );
    explicit PhysicalDevice(
        Instance const &&,
        PhysicalDeviceRequests const & = { },
        vk::raii::SurfaceKHR const * = nullptr
    ) = delete;
    PhysicalDevice() = delete;

    ~PhysicalDevice() noexcept = default;

    PhysicalDevice(PhysicalDevice const &) = delete;
    PhysicalDevice(PhysicalDevice &&) = delete;

    PhysicalDevice & operator=(PhysicalDevice const &) = delete;
    PhysicalDevice & operator=(PhysicalDevice &&) = delete;

    [[nodiscard]]
    auto const & native() const noexcept
    {
        return _native;
    }

    [[nodiscard]]
    auto const & plan() const noexcept
    {
        return _plan;
    }

    [[nodiscard]]
    std::string_view name() const noexcept
    {
        return _name;
    }

    [[nodiscard]] auto const & instance() const noexcept
    {
        return _instance;
    }

    [[nodiscard]]
    auto const &rejections() const noexcept
    {
        return _rejections;
    }

private:
    vk::raii::PhysicalDevice _native { nullptr };

    PhysicalDevicePlan _plan;
    std::string _name;

    std::vector<RejectedPhysicalDevice> _rejections;

    Instance const &_instance;
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_HPP