#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"

namespace cb::vulkan
{

// =================================================================================================
PipelineLayout::PipelineLayout(LogicalDevice const &device)
{
    vk::PipelineLayoutCreateInfo const create_info { };

    _native = device.native().createPipelineLayout(create_info);
}

// =================================================================================================
PipelineLayout &PipelineLayout::operator=(PipelineLayout &&rhs) noexcept
{
    if(this != &rhs)
    {
        _native.clear();
        _native = std::exchange(rhs._native, nullptr);
    }

    return *this;
}

} // namespace cb::vulkan