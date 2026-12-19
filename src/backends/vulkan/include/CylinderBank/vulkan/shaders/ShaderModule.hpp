#ifndef CYLINDERBANK_VULKAN_SHADERS_SHADERMODULE_HPP
#define CYLINDERBANK_VULKAN_SHADERS_SHADERMODULE_HPP

#include <vulkan/vulkan_raii.hpp>
#include <cstdint>
#include <span>

namespace cb::vulkan
{

class LogicalDevice;

class ShaderModule final
{
public:
    ShaderModule(LogicalDevice const &device, std::span<std::uint32_t const> code);
    ShaderModule(LogicalDevice const &&, std::span<std::uint32_t const> code) = delete;
    ShaderModule() = delete;

    ~ShaderModule() noexcept = default;

    ShaderModule(ShaderModule const &) = delete;
    ShaderModule(ShaderModule &&) noexcept = default;

    ShaderModule & operator=(ShaderModule const &) = delete;
    ShaderModule & operator=(ShaderModule &&) noexcept ;

    [[nodiscard]] auto handle() const noexcept
    {
        return *_native;
    }

private:
    vk::raii::ShaderModule _native { nullptr };
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_SHADERS_SHADERMODULE_HPP