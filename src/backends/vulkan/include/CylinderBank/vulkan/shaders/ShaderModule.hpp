#ifndef CYLINDERBANK_VULKAN_SHADERS_SHADERMODULE_HPP
#define CYLINDERBANK_VULKAN_SHADERS_SHADERMODULE_HPP

#include <vulkan/vulkan_raii.hpp>
#include <cstdint>
#include <span>

namespace cb::vulkan
{

class LogicalDevice;

class ShaderModule
{
public:
    ShaderModule(LogicalDevice const &device, std::span<std::uint32_t const> code);
    ShaderModule() = delete;

    ~ShaderModule() noexcept = default;

    ShaderModule(LogicalDevice const &&, std::span<std::uint32_t const> code) = delete;

    ShaderModule(ShaderModule const &) = delete;
    ShaderModule(ShaderModule &&) noexcept = default;

    ShaderModule & operator=(ShaderModule const &) = delete;
    ShaderModule & operator=(ShaderModule &&) noexcept ;

    [[nodiscard]] auto handle() const
    {
        return *_native;
    }

private:
    vk::raii::ShaderModule _native { nullptr };

    LogicalDevice const &_device;
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_SHADERS_SHADERMODULE_HPP