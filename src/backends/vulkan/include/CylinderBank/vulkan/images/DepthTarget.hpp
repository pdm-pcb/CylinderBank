#ifndef CYLINDERBANK_VULKAN_IMAGES_DEPTHTARGET_HPP
#define CYLINDERBANK_VULKAN_IMAGES_DEPTHTARGET_HPP

#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/ImageView.hpp"

#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

class MemoryAllocator;
class LogicalDevice;

class DepthTarget final
{
public:
    struct DepthConfig final
    {
        vk::Extent2D extent { };
        bool enable_readback { false };
    };

    DepthTarget(MemoryAllocator const &allocator,
                LogicalDevice const &logical_device,
                DepthConfig const &config);

    DepthTarget(MemoryAllocator const &&,
                LogicalDevice const &,
                DepthConfig const &) = delete;

    DepthTarget(MemoryAllocator const &,
                LogicalDevice const &&,
                DepthConfig const &) = delete;

    DepthTarget() = delete;

    ~DepthTarget() noexcept = default;

    DepthTarget(DepthTarget const &) = delete;
    DepthTarget(DepthTarget &&) noexcept = default;

    DepthTarget & operator=(DepthTarget const &) = delete;
    DepthTarget & operator=(DepthTarget &&) = delete;

    [[nodiscard]]
    Image const & image() const noexcept
    {
        return _image;
    }

    [[nodiscard]]
    vk::ImageView view_handle() const noexcept
    {
        return _view.handle();
    }

    [[nodiscard]]
    vk::Extent2D extent() const noexcept
    {
        return _image.description().extent;
    }

    [[nodiscard]]
    vk::Format format() const noexcept
    {
        return _image.description().format;
    }

private:
    Image _image;
    ImageView _view;
};

void record_depth_barrier_for_clear(vk::CommandBuffer cmd, DepthTarget const &depth_target);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_IMAGES_DEPTHTARGET_HPP