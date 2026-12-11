#ifndef CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_HPP
#define CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_HPP

#include <vulkan/vulkan_raii.hpp>

#include "CylinderBank/vulkan/devices/physical_device_selection.hpp"

namespace cb::vulkan
{

class Instance;

class PhysicalDevice final
{
public:
    explicit PhysicalDevice(
        Instance const &instance,
        PhysicalDeviceRequirements const &requirements = { }
    );

    explicit PhysicalDevice(
        Instance const &&,
        PhysicalDeviceRequirements const & = { }
    ) = delete;

    ~PhysicalDevice() = default;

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

private:
    vk::raii::PhysicalDevice _native { nullptr };
    PhysicalDevicePlan _plan;
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_PHYSICAL_DEVICE_HPP