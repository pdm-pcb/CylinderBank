#ifndef CYLINDERBANK_VULKAN_IMAGES_IMAGEVIEW_HPP
#define CYLINDERBANK_VULKAN_IMAGES_IMAGEVIEW_HPP

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

class LogicalDevice;
class Image;

class ImageView final
{
public:
    ImageView(LogicalDevice const &device,
              Image const &image,
              vk::ImageSubresourceRange const &range);

    ImageView() = delete;

    ~ImageView() noexcept = default;

    ImageView(LogicalDevice const &&,
              Image const &,
              vk::ImageSubresourceRange const &) = delete;

    ImageView(LogicalDevice const &,
              Image const &&,
              vk::ImageSubresourceRange const &) = delete;

    ImageView(ImageView const &) = delete;
    ImageView(ImageView &&) noexcept = default;

    ImageView & operator=(ImageView const &) = delete;
    ImageView & operator=(ImageView &&) noexcept ;

    [[nodiscard]] auto native() const noexcept
    {
        return *_native;
    }

private:
    vk::raii::ImageView _native { nullptr };
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_IMAGES_IMAGEVIEW_HPP