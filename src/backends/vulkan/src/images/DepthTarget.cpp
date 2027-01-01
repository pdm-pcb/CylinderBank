#include "CylinderBank/vulkan/images/DepthTarget.hpp"

#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/images/ImageDesc.hpp"
#include "CylinderBank/vulkan/images/depth_format.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"

#include <format>
#include <stdexcept>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

namespace
{

// ================================================================================================
[[nodiscard]]
ImageDesc make_depth_image_desc(PhysicalDevice const &device,
                                DepthTarget::DepthConfig const &config)
{
    auto const format = negotiate_depth_format(device, config.extent);

    if(!format)
    {
        throw std::runtime_error {
            std::format(
                "No supported depth format for extent {}x{} on device '{}'.",
                config.extent.width,
                config.extent.height,
                device.name()
            )
        };
    }

    vk::ImageUsageFlags usage = vk::ImageUsageFlagBits::eDepthStencilAttachment;

    if(config.enable_readback)
    {
        usage |= vk::ImageUsageFlagBits::eTransferSrc;
    }

    return {
        .extent = config.extent,
        .format = *format,
        .usage = usage,
        .mip_levels = 1U,
        .array_layers = 1U,
    };
}

}

// ================================================================================================
DepthTarget::DepthTarget(MemoryAllocator const &allocator,
                         LogicalDevice const &logical_device,
                         DepthConfig const &config)
    : _image {
        allocator,
        make_depth_image_desc(logical_device.physical_device(), config),
    },
    _view {
        logical_device,
        _image,
        full_subresource_range(_image.description(),
                            vk::ImageAspectFlagBits::eDepth),
    }
{
}

// ================================================================================================
void record_depth_barrier_for_clear(vk::CommandBuffer const cmd, DepthTarget const &depth_target)
{
    auto const &depth = depth_target.image();

    auto const range =
        full_subresource_range(depth.description(), vk::ImageAspectFlagBits::eDepth);

    auto constexpr stage_flags = vk::PipelineStageFlagBits2::eEarlyFragmentTests
                                 | vk::PipelineStageFlagBits2::eLateFragmentTests;

    auto const barrier = make_image_barrier(
        depth.handle(),
        range,
        {
            .layout = vk::ImageLayout::eUndefined,
            .stages = stage_flags,
            .access = vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        },
        {
            .layout = vk::ImageLayout::eDepthStencilAttachmentOptimal,
            .stages = stage_flags,
            .access = vk::AccessFlagBits2::eDepthStencilAttachmentRead
                      | vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        }
    );

    record_image_barrier(cmd, barrier);
}

} // namespace cb::vulkan