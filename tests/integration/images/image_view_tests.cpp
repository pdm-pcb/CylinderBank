#include "CylinderBank/vulkan/images/ImageView.hpp"
#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"

#include <gtest/gtest.h>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

static_assert(!std::is_default_constructible_v<ImageView>);
static_assert(!std::is_copy_constructible_v<ImageView>);
static_assert(!std::is_constructible_v<ImageView, ImageView &>);
static_assert(!std::is_constructible_v<ImageView, ImageView const &&>);
static_assert(!std::is_copy_assignable_v<ImageView>);
static_assert(!std::is_assignable_v<ImageView &, ImageView &>);
static_assert(!std::is_assignable_v<ImageView &, ImageView const &&>);
static_assert(std::is_nothrow_move_constructible_v<ImageView>);
static_assert(std::is_nothrow_move_assignable_v<ImageView>);
static_assert(std::is_nothrow_destructible_v<ImageView>);

// Accept lvalue parents; reject temporary images.
static_assert(std::is_constructible_v<ImageView, LogicalDevice &, Image &,
                                      vk::ImageSubresourceRange const &>);
static_assert(std::is_constructible_v<ImageView, LogicalDevice &, Image const &,
                                      vk::ImageSubresourceRange const &>);
static_assert(!std::is_constructible_v<ImageView, LogicalDevice &, Image &&,
                                       vk::ImageSubresourceRange const &>);
static_assert(!std::is_constructible_v<ImageView, LogicalDevice &, Image const &&,
                                       vk::ImageSubresourceRange const &>);

// Repeat for a const logical device.
static_assert(std::is_constructible_v<ImageView, LogicalDevice const &, Image &,
                                      vk::ImageSubresourceRange const &>);
static_assert(std::is_constructible_v<ImageView, LogicalDevice const &, Image const &,
                                      vk::ImageSubresourceRange const &>);
static_assert(!std::is_constructible_v<ImageView, LogicalDevice const &, Image &&,
                                       vk::ImageSubresourceRange const &>);
static_assert(!std::is_constructible_v<ImageView, LogicalDevice const &, Image const &&,
                                       vk::ImageSubresourceRange const &>);

// Reject a temporary logical device regardless of the image category.
static_assert(!std::is_constructible_v<ImageView, LogicalDevice &&, Image &,
                                       vk::ImageSubresourceRange const &>);
static_assert(!std::is_constructible_v<ImageView, LogicalDevice &&, Image const &,
                                       vk::ImageSubresourceRange const &>);
static_assert(!std::is_constructible_v<ImageView, LogicalDevice &&, Image &&,
                                       vk::ImageSubresourceRange const &>);
static_assert(!std::is_constructible_v<ImageView, LogicalDevice &&, Image const &&,
                                       vk::ImageSubresourceRange const &>);

// Repeat for a const temporary logical device.
static_assert(!std::is_constructible_v<ImageView, LogicalDevice const &&, Image &,
                                       vk::ImageSubresourceRange const &>);
static_assert(!std::is_constructible_v<ImageView, LogicalDevice const &&, Image const &,
                                       vk::ImageSubresourceRange const &>);
static_assert(!std::is_constructible_v<ImageView, LogicalDevice const &&, Image &&,
                                       vk::ImageSubresourceRange const &>);
static_assert(!std::is_constructible_v<ImageView, LogicalDevice const &&, Image const &&,
                                       vk::ImageSubresourceRange const &>);

TEST_F(ValidatedVulkanMemory, CreatesImageView)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled,
        },
    };

    auto const range = full_subresource_range(
        image.description(),
        vk::ImageAspectFlagBits::eColor);

    ImageView const view {
        *_logical_device,
        image,
        range,
    };

    EXPECT_TRUE(view.handle());
}

TEST_F(ValidatedVulkanMemory, CreatesIndependentImageViews)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled,
        },
    };

    auto const range = full_subresource_range(
        image.description(),
        vk::ImageAspectFlagBits::eColor);

    ImageView const view_a {
        *_logical_device,
        image,
        range,
    };

    ImageView const view_b {
        *_logical_device,
        image,
        range,
    };

    ASSERT_TRUE(view_a.handle());
    ASSERT_TRUE(view_b.handle());
}

TEST_F(ValidatedVulkanMemory, MoveConstructsImageView)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled,
        },
    };

    auto const range = full_subresource_range(
        image.description(),
        vk::ImageAspectFlagBits::eColor);

    ImageView view_a {
        *_logical_device,
        image,
        range,
    };

    auto const original_handle = view_a.handle();
    ASSERT_TRUE(original_handle);

    ImageView const view_b { std::move(view_a) };

    EXPECT_FALSE(view_a.handle());

    EXPECT_EQ(view_b.handle(), original_handle);
}

TEST_F(ValidatedVulkanMemory, MoveAssignsImageView)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled,
        },
    };

    auto const range = full_subresource_range(
        image.description(),
        vk::ImageAspectFlagBits::eColor);

    ImageView view_a {
        *_logical_device,
        image,
        range,
    };

    ImageView view_b {
        *_logical_device,
        image,
        range,
    };

    ASSERT_TRUE(view_a.handle());
    ASSERT_TRUE(view_b.handle());

    auto const original_handle = view_a.handle();

    view_b = std::move(view_a);

    EXPECT_FALSE(view_a.handle());
    EXPECT_EQ(view_b.handle(), original_handle);
}

TEST_F(ValidatedVulkanMemory, SelfMoveAssignsImageView)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled,
        },
    };

    auto const range = full_subresource_range(
        image.description(),
        vk::ImageAspectFlagBits::eColor);

    ImageView view {
        *_logical_device,
        image,
        range,
    };

    ASSERT_TRUE(view.handle());

    auto const original_handle = view.handle();
    view.operator=(std::move(view));

    EXPECT_EQ(view.handle(), original_handle);
}

TEST_F(ValidatedVulkanMemory, CreatesSingleMipLevelView)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled,
            .mip_levels = 4U,
        },
    };

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 2U,
        .levelCount = 1U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    ImageView const view {
        *_logical_device,
        image,
        range,
    };

    EXPECT_TRUE(view.handle());
}

TEST_F(ValidatedVulkanMemory, CreatesViewsOfDifferentMipLevels)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled,
            .mip_levels = 4U,
        },
    };

    vk::ImageSubresourceRange const range_a {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    ImageView const view_a {
        *_logical_device,
        image,
        range_a,
    };

    ASSERT_TRUE(view_a.handle());

    vk::ImageSubresourceRange const range_b {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 2U,
        .levelCount = 2U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    ImageView const view_b {
        *_logical_device,
        image,
        range_b,
    };

    ASSERT_TRUE(view_b.handle());
}

TEST_F(ValidatedVulkanMemory, CreatesMultipleArrayLayerView)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled,
            .array_layers = 4U,
        },
    };

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 0U,
        .levelCount = 1U,
        .baseArrayLayer = 1U,
        .layerCount = 2U,
    };

    ImageView const view {
        *_logical_device,
        image,
        range,
    };

    ASSERT_TRUE(view.handle());
}

TEST_F(ValidatedVulkanMemory, RejectsInvalidSubresourceRange)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 64U, .height = 64U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled,
            .mip_levels = 4U,
        },
    };

    vk::ImageSubresourceRange const range {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .baseMipLevel = 3U,
        .levelCount = 2U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    EXPECT_THROW((ImageView { *_logical_device, image, range }), std::invalid_argument);
}

} // namespace cb::vulkan