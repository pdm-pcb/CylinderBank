#include "CylinderBank/vulkan/images/depth_format.hpp"

#include <gtest/gtest.h>

#include <array>
#include <stdexcept>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

// Establishes a deterministic preference
TEST(DepthFormatSelection, PrefersD32WhenBothSupported)
{
    std::array const supported {
        DepthFormatSupport {
            .format = vk::Format::eD16Unorm,
            .max_extent = { .width = 4096U, .height = 4096U },
        },
        DepthFormatSupport {
            .format = vk::Format::eD32Sfloat,
            .max_extent = { .width = 4096U, .height = 4096U },
        },
    };

    auto const selected =
        choose_depth_format(supported, { .width = 1920U, .height = 1080U });

    ASSERT_TRUE(selected.has_value());
    EXPECT_EQ(*selected, vk::Format::eD32Sfloat);
}


// Prevents assumptions about desktop hardware capabilities.
TEST(DepthFormatSelection, FallsBackToD16)
{
    std::array const supported {
        DepthFormatSupport {
            .format = vk::Format::eD32Sfloat,
            .max_extent = { .width = 1280U, .height = 720U },
        },
        DepthFormatSupport {
            .format = vk::Format::eD16Unorm,
            .max_extent = { .width = 4096U, .height = 4096U },
        },
    };

    auto const selected =
        choose_depth_format(supported, { .width = 1920U, .height = 1080U });

    ASSERT_TRUE(selected.has_value());
    EXPECT_EQ(*selected, vk::Format::eD16Unorm);
}

// Provides a meaningful negotiation failure.
TEST(DepthFormatSelection, RejectsWhenNoCandidateSupported)
{
    std::array const supported {
        DepthFormatSupport {
            .format = vk::Format::eD32Sfloat,
            .max_extent = { .width = 1280U, .height = 720U },
        },
        DepthFormatSupport {
            .format = vk::Format::eD16Unorm,
            .max_extent = { .width = 1280U, .height = 720U },
        },
    };

    auto const selected =
        choose_depth_format(supported, { .width = 1920U, .height = 1080U });

    EXPECT_FALSE(selected.has_value());
}

// Verifies negotiation failure when no candidates are available.
TEST(DepthFormatSelection, RejectsEmptySupportedFormats)
{
    EXPECT_THROW(
        static_cast<void>(choose_depth_format({ },
{
            .width = 1920U,
            .height = 1080U,
        })),
        std::invalid_argument);
}

// Prevents invalid resource creation.
TEST(DepthFormatSelection, RejectsInvalidExtent)
{
    std::array const supported {
        DepthFormatSupport {
            .format = vk::Format::eD16Unorm,
            .max_extent = { .width = 4096U, .height = 4096U },
        },
        DepthFormatSupport {
            .format = vk::Format::eD32Sfloat,
            .max_extent = { .width = 4096U, .height = 4096U },
        },
    };

    EXPECT_THROW(
        static_cast<void>(choose_depth_format(supported,
{
            .width = 1920U,
            .height = 0U,
        })),
        std::invalid_argument);

    EXPECT_THROW(
        static_cast<void>(choose_depth_format(supported,
{
            .width = 0U,
            .height = 1080U,
        })),
        std::invalid_argument);
}

// Detects lexicographical extent comparisons.
TEST(DepthFormatSelection, FallsBackWhenPreferredFormatExceedsExtentDimension)
{
    std::array const supported {
        DepthFormatSupport {
            .format = vk::Format::eD16Unorm,
            .max_extent = { .width = 4096U, .height = 4096U },
        },
        DepthFormatSupport {
            .format = vk::Format::eD32Sfloat,
            .max_extent = { .width = 800U, .height = 600U },
        },
    };

    auto selected =
        choose_depth_format(supported, { .width = 1920U, .height = 240U });

    ASSERT_TRUE(selected.has_value());
    EXPECT_EQ(*selected, vk::Format::eD16Unorm);

    selected = choose_depth_format(supported, { .width = 320U, .height = 1080U });

    ASSERT_TRUE(selected.has_value());
    EXPECT_EQ(*selected, vk::Format::eD16Unorm);
}

// Verifies inclusive bounds.
TEST(DepthFormatSelection, AcceptsExactMaximumExtent)
{
    std::array const supported {
        DepthFormatSupport {
            .format = vk::Format::eD16Unorm,
            .max_extent = { .width = 4096U, .height = 4096U },
        },
        DepthFormatSupport {
            .format = vk::Format::eD32Sfloat,
            .max_extent = { .width = 4096U, .height = 4096U },
        },
    };

    auto const selected =
        choose_depth_format(supported, { .width = 4096U, .height = 4096U });

    ASSERT_TRUE(selected.has_value());
    EXPECT_EQ(*selected, vk::Format::eD32Sfloat);
}

} // namespace cb::vulkan