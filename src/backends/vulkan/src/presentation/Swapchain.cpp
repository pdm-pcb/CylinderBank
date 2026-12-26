#include "CylinderBank/vulkan/presentation/Swapchain.hpp"

#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"

namespace cb::vulkan
{
Swapchain::Swapchain(LogicalDevice const &device,
                     vk::raii::SurfaceKHR const &surface,
                     vk::Extent2D const requested_extent)
{
    auto const present_family = device.present_queue_family_index();

    if(!present_family || !device.present_queue())
    {
        throw std::invalid_argument { "Swapchain requires a presentation-capable device." };
    }

    auto const &physical = device.physical_device().native();

    if(!physical.getSurfaceSupportKHR(*present_family, *surface))
    {
        throw std::invalid_argument { "Presentation queue does not support the surface." };
    }

    auto const capabilities = physical.getSurfaceCapabilitiesKHR(*surface);
    auto const formats = physical.getSurfaceFormatsKHR(*surface);
    auto const modes = physical.getSurfacePresentModesKHR(*surface);
    auto const config =
        choose_swapchain_config(capabilities, formats, modes, requested_extent);

    if(!config && config.error() == SwapchainRejection::UnavailableExtent)
    {
        throw SwapchainExtentUnavailable();
    }

    if(!config)
    {
        throw std::runtime_error { "Could not negotiate a swapchain configuration." };
    }

    _config = *config;

    std::array const families {
        device.graphics_queue_family_index(),
        *present_family,
    };

    bool const concurrent = families[0] != families[1];

    vk::SwapchainCreateInfoKHR const create_info {
        .surface          = *surface,
        .minImageCount    = _config.min_image_count,
        .imageFormat      = _config.surface_format.format,
        .imageColorSpace  = _config.surface_format.colorSpace,
        .imageExtent      = _config.extent,
        .imageArrayLayers = 1U,
        .imageUsage       = vk::ImageUsageFlagBits::eColorAttachment,

        .imageSharingMode = concurrent ? vk::SharingMode::eConcurrent : vk::SharingMode::eExclusive,

        .queueFamilyIndexCount = concurrent ? 2U : 0U,
        .pQueueFamilyIndices   = concurrent ? families.data() : nullptr,

        .preTransform   = _config.pre_transform,
        .compositeAlpha = _config.composite_alpha,
        .presentMode    = _config.present_mode,
        .clipped        = vk::True,
        .oldSwapchain   = { },
    };

    _native = vk::raii::SwapchainKHR {device.native(), create_info };

    auto const images = _native.getImages();

    _images.reserve(images.size());

    for(auto const image : images)
    {
        vk::ImageViewCreateInfo const view_info {
            .image = image,
            .viewType = vk::ImageViewType::e2D,
            .format = _config.surface_format.format,
            .subresourceRange = {
                .aspectMask = vk::ImageAspectFlagBits::eColor,
                .baseMipLevel = 0U,
                .levelCount = 1U,
                .baseArrayLayer = 0U,
                .layerCount = 1U,
            },
        };

        _images.push_back(SwapchainImage {
            .image = image,
            .view =
                vk::raii::ImageView {
                    device.native(),
                    view_info,
                },
            .render_finished =
                vk::raii::Semaphore {
                    device.native(),
                    vk::SemaphoreCreateInfo { },
                },
        });
    }
}

} // namespace cb::vulkan