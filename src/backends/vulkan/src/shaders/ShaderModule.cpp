#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"

namespace cb::vulkan
{

// =================================================================================================
ShaderModule::ShaderModule(LogicalDevice const &device, std::span<std::uint32_t const> const code)
    : _device { device }
{
    validate_spirv_header(code);

    vk::ShaderModuleCreateInfo const create_info {
        .codeSize = code.size_bytes(),
        .pCode = code.data(),
    };

    _native = _device.native().createShaderModule(create_info);
}

// =================================================================================================
ShaderModule &ShaderModule::operator=(ShaderModule &&rhs) noexcept
{
    if(this != &rhs)
    {
        _native.clear();
        _native = std::exchange(rhs._native, nullptr);
    }

    return *this;
}

} // namespace cb::vulkan