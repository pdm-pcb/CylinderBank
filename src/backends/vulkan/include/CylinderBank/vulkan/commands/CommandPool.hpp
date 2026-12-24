#ifndef CYLINDERBANK_VULKAN_COMMANDS_COMMAND_POOL_HPP
#define CYLINDERBANK_VULKAN_COMMANDS_COMMAND_POOL_HPP

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"

#include <vulkan/vulkan_raii.hpp>
#include <cstdint>
#include <limits>

namespace cb::vulkan
{

class CommandPool final
{
public:
    CommandPool(LogicalDevice const &device, std::uint32_t queue_family_index);
    CommandPool(LogicalDevice const &&, std::uint32_t queue_family_index) = delete;
    CommandPool() = delete;

    ~CommandPool() noexcept = default;

    CommandPool(CommandPool const &) = delete;
    CommandPool(CommandPool &&) = delete;

    CommandPool & operator=(CommandPool const &) = delete;
    CommandPool & operator=(CommandPool &&) = delete;

    [[nodiscard]]
    vk::raii::CommandBuffers allocate_primary_buffers(std::uint32_t count = 1U) const &;

    // Any buffers allocated from this pool must not have pending execution
    // in order for the pool to reset.
    void reset() const &
    {
        _native.reset();
    }

    [[nodiscard]] auto const & native()const noexcept
    {
        return _native;
    }

    [[nodiscard]] auto queue_family_index() const noexcept
    {
        return _queue_family_index;
    }

private:
    LogicalDevice const &_device;
    std::uint32_t _queue_family_index { std::numeric_limits<std::uint32_t>::max() };

    vk::raii::CommandPool _native { nullptr };
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_COMMANDS_COMMAND_POOL_HPP