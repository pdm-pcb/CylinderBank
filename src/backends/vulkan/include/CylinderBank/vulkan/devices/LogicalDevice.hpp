#ifndef CYLINDERBANK_VULKAN_DEVICES_LOGICAL_DEVICE_HPP
#define CYLINDERBANK_VULKAN_DEVICES_LOGICAL_DEVICE_HPP

#include <vulkan/vulkan_raii.hpp>
#include <cstdint>
#include <limits>
#include <optional>

namespace cb::vulkan
{

class PhysicalDevice;

class LogicalDevice final
{
public:
    explicit LogicalDevice(PhysicalDevice const &physical_device);
    explicit LogicalDevice(PhysicalDevice const &&) = delete;
    LogicalDevice() = delete;

    ~LogicalDevice() noexcept = default;

    LogicalDevice(LogicalDevice const &) = delete;
    LogicalDevice(LogicalDevice &&) = delete;

    LogicalDevice & operator=(LogicalDevice const &) = delete;
    LogicalDevice & operator=(LogicalDevice &&) = delete;

    [[nodiscard]] auto const & native() const noexcept
    {
        return _native;
    }

    [[nodiscard]] auto const & graphics_queue() const noexcept
    {
        return _graphics_queue;
    }

    [[nodiscard]] std::uint32_t graphics_queue_family_index() const noexcept
    {
        return _graphics_queue_family_index;
    }

    [[nodiscard]] std::optional<vk::raii::Queue> const & present_queue() const noexcept
    {
        return _present_queue;
    }

    [[nodiscard]] std::optional<std::uint32_t> present_queue_family_index() const noexcept
    {
        return _present_queue_family_index;
    }

    [[nodiscard]] std::uint32_t api_version() const noexcept
    {
        return _api_version;
    }

    [[nodiscard]] auto const & physical_device() const noexcept
    {
        return _physical_device;
    }

private:
    vk::raii::Device _native         { nullptr };
    vk::raii::Queue  _graphics_queue { nullptr };

    std::optional<vk::raii::Queue> _present_queue { std::nullopt };

    std::uint32_t _graphics_queue_family_index {
        std::numeric_limits<std::uint32_t>::max()
    };

    std::optional<std::uint32_t> _present_queue_family_index { std::nullopt };

    std::uint32_t _api_version { vk::ApiVersion14 };

    PhysicalDevice const &_physical_device;
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_DEVICES_LOGICAL_DEVICE_HPP