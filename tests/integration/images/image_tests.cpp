#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/ImageDesc.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"

#include <gtest/gtest.h>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

static_assert(!std::is_default_constructible_v<Image>);
static_assert(!std::is_copy_constructible_v<Image>);
static_assert(!std::is_constructible_v<Image, Image &>);
static_assert(!std::is_constructible_v<Image, Image const &&>);
static_assert(!std::is_copy_assignable_v<Image>);
static_assert(!std::is_assignable_v<Image &, Image &>);
static_assert(!std::is_assignable_v<Image &, Image const &&>);
static_assert(std::is_nothrow_move_constructible_v<Image>);
static_assert(std::is_nothrow_move_assignable_v<Image>);
static_assert(std::is_nothrow_destructible_v<Image>);

static_assert(std::is_constructible_v<Image, MemoryAllocator &, ImageDesc const &>);
static_assert(std::is_constructible_v<Image, MemoryAllocator const &, ImageDesc const &>);

// Reject temporary parent objects.
static_assert(!std::is_constructible_v<Image, MemoryAllocator &&, ImageDesc const &>);
static_assert(!std::is_constructible_v<Image, MemoryAllocator const &&, ImageDesc const &>);

TEST_F(ValidatedVulkanMemory, CreatesAndDestroysImage)
{
    Image const image {
        *_allocator,
        {
            .extent = { .width = 256U, .height = 256U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst,
        },
    };

    ASSERT_TRUE(image.handle());

    EXPECT_EQ(image.description().extent.width, 256U);
    EXPECT_EQ(image.description().extent.height, 256U);
    EXPECT_EQ(image.description().format, vk::Format::eR8G8B8A8Unorm);
}

TEST_F(ValidatedVulkanMemory, RejectsInvalidDescription)
{
    ImageDesc const invalid_desc {
        .extent = { .width = 0U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled,
    };

    EXPECT_THROW(
        ( Image { *_allocator, invalid_desc } ),
        std::invalid_argument
    );
}

TEST_F(ValidatedVulkanMemory, MoveConstructsImage)
{
    Image image_a {
        *_allocator,
        {
            .extent = { .width = 256U, .height = 256U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst,
        },
    };

    ASSERT_TRUE(image_a.handle());
    auto const original_handle = image_a.handle();

    Image image_b { std::move(image_a) };

    EXPECT_EQ(image_b.handle(), original_handle);
    EXPECT_FALSE(image_a.handle());
}

TEST_F(ValidatedVulkanMemory, MoveAssignsImage)
{
    ImageDesc const desc {
        .extent = { .width = 256U, .height = 256U },
        .format = vk::Format::eR8G8B8A8Unorm,
        .usage = vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst,
    };

    Image image_a { *_allocator, desc };
    Image image_b { *_allocator, desc };

    ASSERT_TRUE(image_a.handle());
    ASSERT_TRUE(image_b.handle());
    ASSERT_NE(image_a.handle(), image_b.handle());

    auto const original_handle = image_a.handle();

    image_b = std::move(image_a);

    EXPECT_EQ(image_b.handle(), original_handle);
    EXPECT_FALSE(image_a.handle());
}

TEST_F(ValidatedVulkanMemory, SupportsSelfMoveAssignment)
{
    Image image_a {
        *_allocator,
        {
            .extent = { .width = 256U, .height = 256U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled | vk::ImageUsageFlagBits::eTransferDst,
        },
    };

    ASSERT_TRUE(image_a.handle());

    auto const original_handle = image_a.handle();

    image_a.operator=(std::move(image_a));

    EXPECT_EQ(image_a.handle(), original_handle);
}

TEST_F(ValidatedVulkanMemory, PreservesDescriptionAfterMove)
{
    Image image_a {
        *_allocator,
        {
            .extent = { .width = 256U, .height = 256U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eSampled,
        },
    };

    ASSERT_TRUE(image_a.handle());
    EXPECT_EQ(image_a.description().extent.width, 256U);
    EXPECT_EQ(image_a.description().usage, vk::ImageUsageFlagBits::eSampled);

    Image image_b {
        *_allocator,
        {
            .extent = { .width = 512U, .height = 512U },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eColorAttachment,
        },
    };

    ASSERT_TRUE(image_b.handle());

    image_a = std::move(image_b);

    EXPECT_TRUE(image_a.handle());
    EXPECT_FALSE(image_b.handle());
    EXPECT_EQ(image_a.description().extent.width, 512U);
    EXPECT_EQ(image_a.description().usage, vk::ImageUsageFlagBits::eColorAttachment);
}

} // namespace cb::vulkan