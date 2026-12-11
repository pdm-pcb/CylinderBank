#ifndef CYLINDERBANK_VULKAN_DEVICES_LOGICAL_DEVICE_HPP
#define CYLINDERBANK_VULKAN_DEVICES_LOGICAL_DEVICE_HPP

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

class PhysicalDevice;

class LogicalDevice final
{
public:
    explicit LogicalDevice(PhysicalDevice const &physical_device);

    explicit LogicalDevice(PhysicalDevice const &&) = delete;

    ~LogicalDevice() = default;

    LogicalDevice(LogicalDevice const &) = delete;
    LogicalDevice(LogicalDevice &&) = delete;

    LogicalDevice & operator=(LogicalDevice const &) = delete;
    LogicalDevice & operator=(LogicalDevice &&) = delete;

    [[nodiscard]] auto const & native() const noexcept
    {
        return _native;
    }

private:
    vk::raii::Device _native { nullptr };
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_LOGICAL_DEVICE_HPP